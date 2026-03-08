#pragma
#include <atomic>

namespace lyj {
namespace ptr {

template<typename T>
class shared_ptr{
private:
    T* ptr = nullptr;
    std::atomic<size_t>* ref_count = nullptr;

    void release() noexcept{
        if(!ref_count) return;

        if(--(*ref_count) == 0){
            delete ptr;
            delete ref_count;
            ptr = nullptr;
            ref_count = nullptr;
        }
    }
public:

    shared_ptr() = default;
    // 从原始指针构造，独占资源
    explicit shared_ptr(T* raw_ptr) : ptr(raw_ptr),ref_count(new std::atomic<size_t>(1)) {}
    ~shared_ptr() { release(); }

    // 拷贝构造
    shared_ptr(const shared_ptr& other) noexcept : ptr(other.ptr),ref_count(other.ref_count){
        if(ref_count) (*ref_count)++; 
    }

    // 拷贝赋值
    shared_ptr& operator=(const shared_ptr& other) noexcept{
        if(this != &other){
            release();
            ptr = other.ptr;
            ref_count = other.ref_count;
            if(ref_count) (*ref_count)++;
        }
        return *this;
    }

    // 移动构造
    shared_ptr(shared_ptr&& other) noexcept : ptr(other.ptr),ref_count(other.ref_count){
        other.ptr = nullptr;
        other.ref_count = nullptr;
    }

    // 移动赋值
    shared_ptr& operator=(shared_ptr&& other) noexcept{
        if(this != &other){
            release();
            ptr = other.ptr;
            ref_count = other.ref_count;
            other.ptr = nullptr;
            other.ref_count = nullptr;
        }
        return *this;
    }

    // 工具函数
    size_t use_count() const { return ref_count ? ref_count->load() : 0; }
    T& operator*() noexcept { return *ptr; }
    T* operator->() noexcept { return ptr; }
    explicit operator bool() noexcept { return ptr != nullptr; }
    T* get() const noexcept { return ptr; }

    void reset(T* p = nullptr) noexcept {
        release();
        if(p){
            ptr = p;
            ref_count = new std::atomic<size_t>(1);
        } 
    }

};
}   // namespace ptr
}   // namespace lyj