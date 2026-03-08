#pragma once
#include <memory>

namespace lyj {
namespace ptr {

template <typename T, typename Deleter = std::default_delete<T>>
class unique_ptr
{
private:
    T* ptr = nullptr;
    Deleter deleter;
public:
    explicit unique_ptr(T* p = nullptr) noexcept :ptr(p) {}
    ~unique_ptr() noexcept {
        if(ptr) deleter(ptr);
    }

    // 禁用拷贝构造和赋值
    unique_ptr(const unique_ptr& other) = delete;
    unique_ptr& operator=(const unique_ptr& other) = delete;

    // 移动构造
    unique_ptr(unique_ptr&& other) noexcept : ptr(other.ptr){
        other.ptr = nullptr;
    }
    unique_ptr& operator=(unique_ptr&& other) noexcept {
        if(this != &other){
            reset();
            ptr = other.ptr;
            other.ptr = nullptr;
        }
        return *this;
    }

    // 常用函数
    T* get() const { return ptr;}
    T& operator*() noexcept { return *ptr;}
    T* operator->() noexcept { return ptr; }
    explicit operator bool() const noexcept { return ptr != nullptr; }

    void reset(T* p = nullptr) noexcept {
        // 释放旧资源
        if(ptr) deleter(ptr);
        ptr = p;
    }

    T* release() noexcept {
        T* old_ptr = ptr;
        ptr = nullptr;
        return old_ptr;
    }
};

}   // namespace ptr
}   // namespace lyj

