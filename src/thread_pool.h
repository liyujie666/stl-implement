#pragma once

#include <iostream>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <future>
#include <mutex>
#include <thread>
#include <vector>
#include <functional>
#include <cassert>
#include <utility>
#include <stdexcept>

namespace lyj{
    class ThreadPool {
        public:
            ThreadPool(size_t min_threads = std::thread::hardware_concurrency(),
                       size_t max_threads = 0)
                : m_min(std::max<size_t>(1, min_threads)),
                  m_max(max_threads == 0 ? std::max<size_t>(1, m_min) : std::max<size_t>(max_threads, m_min))
            {
                std::cout << "Thread pool inited: " << m_min << std::endl; 
                for (size_t i = 0; i < m_min; ++i) {
                    spawn_worker();
                }
            }
        
            ~ThreadPool() {
                shutdown();
            }
        
            ThreadPool(const ThreadPool&) = delete;
            ThreadPool& operator=(const ThreadPool&) = delete;
        
            template <typename F, typename... Args>
            auto submit(F&& f, Args&&... args)
                -> std::future<typename std::invoke_result_t<F, Args...>>
            {
                using R = typename std::invoke_result_t<F, Args...>;
                using packaged_t = std::packaged_task<R()>;
        
                // bind function and args into a zero-arg callable
                auto bound = std::bind(std::forward<F>(f), std::forward<Args>(args)...);
                auto task_ptr = std::make_shared<packaged_t>(std::move(bound));
                std::future<R> fut = task_ptr->get_future();
        
                {
                    std::lock_guard<std::mutex> lk(m_mutex);
                    if (m_stop.load()) {
                        throw std::runtime_error("submit on stopped ThreadPool");
                    }
        
                    m_tasks.emplace_back([task_ptr]() { (*task_ptr)(); });
        
                    // 如果没有空闲线程且还可以扩容，则扩容一个线程（按需扩容）
                    if (m_idle.load(std::memory_order_relaxed) == 0 && m_total.load(std::memory_order_relaxed) < m_max) {
                        spawn_worker();
                    }
                }
        
                m_cv.notify_one();
                return fut;
            }
        
            void shutdown() {
                bool expected = false;
                if (!m_stop.compare_exchange_strong(expected, true)) {
                    return; // already stopping
                }
        
                {
                    std::lock_guard<std::mutex> lk(m_mutex);
                }
                m_cv.notify_all();
        
                for (auto &t : m_workers) {
                    if (t.joinable()) t.join();
                }
        
                m_workers.clear();
                {
                    std::lock_guard<std::mutex> lk(m_mutex);
                    m_tasks.clear();
                }
                m_total.store(0, std::memory_order_relaxed);
                m_idle.store(0, std::memory_order_relaxed);
            }
        
            bool is_shutdown() const noexcept { return m_stop.load(); }
            size_t total_threads() const noexcept { return m_total.load(); }
            size_t idle_threads() const noexcept { return m_idle.load(); }
        
        private:
            void worker_loop() {
                while (true) {
                    std::function<void()> task;
        
                    {
                        std::unique_lock<std::mutex> lk(m_mutex);
                        ++m_idle;
                        m_cv.wait(lk, [this]() { return m_stop.load() || !m_tasks.empty(); });
                        --m_idle;
        
                        if (m_stop.load() && m_tasks.empty()) {
                            break;
                        }
        
                        assert(!m_tasks.empty());
                        task = std::move(m_tasks.front());
                        m_tasks.pop_front();
                    }
        
                    try {
                        task();
                    } catch (...) {
                        // swallow
                    }
                }
                m_total.fetch_sub(1, std::memory_order_relaxed);
            }
        
            void spawn_worker() {
                m_workers.emplace_back([this]() { worker_loop(); });
                m_total.fetch_add(1, std::memory_order_relaxed);
            }
        
        private:
            std::vector<std::thread> m_workers;
            std::deque<std::function<void()>> m_tasks;
            mutable std::mutex m_mutex;
            std::condition_variable m_cv;
            std::atomic<bool> m_stop{false};
            std::atomic<size_t> m_idle{0};
            std::atomic<size_t> m_total{0};
            const size_t m_min;
            const size_t m_max;
        };      
}