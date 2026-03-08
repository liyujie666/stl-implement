#pragma once
#include <iostream>
namespace lyj{
namespace stl{

template<class T>
class Vector
{
private:
    T* _start;
    T* _finish;
    T* _end_of_storage;
public:
    typedef T* iterator;
    typedef const T* const_iterator;

    // 无参构造
    Vector()
        : _start(nullptr),
          _finish(nullptr),
          _end_of_storage(nullptr)
    {
    }

    // 有参构造
    Vector(size_t n,const T& data = T())
        : _start(nullptr),
          _finish(nullptr),
          _end_of_storage(nullptr)
    {
        resize(n,data);
    }

    Vector(int n,const T& data = T())
        : _start(nullptr),
          _finish(nullptr),
          _end_of_storage(nullptr)
    {
        resize(n,data);
    }
    // 迭代器构造
    template <class InputIterator>
    Vector(InputIterator begin, InputIterator end)
        : _start(nullptr),
          _finish(nullptr),
          _end_of_storage(nullptr)
    {
        while(begin != end){
            push_back(*begin);
            ++begin;
        }
    }

    // 拷贝构造
    Vector(const Vector<T>& vec)
        : _start(nullptr),
          _finish(nullptr),
          _end_of_storage(nullptr)
    {
        _start = new T[vec.capacity()];
        size_t size = vec.size();
        for(int i=0;i < size;++i){
            _start[i] = vec._start[i];
        }
        _finish = _start + size;
        _end_of_storage = _start + vec.capacity();

    }

    ~Vector() {
        if(_start){
            delete _start;
            _start = _finish = _end_of_storage = nullptr;
        }
    }

    // 扩容
    void reserve(size_t n) {
        if(n > capacity()){
            // 分配新的内存
            T* tmp = new T[n];
            // 复制原先数组,并清除原先的内存
            size_t size = _finish - _start;
            if(_start){
                for(int i=0;i < size;++i){
                    tmp[i] = _start[i];
                }
                delete [] _start;
            }
            
            _start = tmp;
            _finish = _start + size;
            _end_of_storage = _start + n;
        }
    }

    void resize(size_t n,T data = T()){
        size_t size = _finish - _start;
        if(n < capacity()){
            _finish = _start + n;
            for(int i = size; i < n; ++i){
                _start[i] = data;
            }
        }else{
            reserve(n);
            for(int i = size; i < n; ++i){
                _start[i] = data;
            }
            _finish = _start + n;
        }
    }

    iterator insert(iterator it,const T& data){
        size_t ppos = it - _start;
        assert(ppos <= size());
        if(_finish == _end_of_storage){
            reserve(capacity() == 0 ? 1 : 2 * capacity());
        }
        size_t end = size();
        while(end > ppos){
            _start[end] = _start[end - 1];
            --end;
        }
        _start[end] = data;
        ++_finish;
        
        return ppos + _start;
    }

    iterator erase(iterator it){
        size_t ppos = it - _start;
        assert(ppos <= size());
        size_t end = size();
        while(ppos < end){
            _start[ppos] = _start[ppos + 1];
            ppos++;
        }

        --_finish;
        return _start + ppos;
    }

    void push_back(const T& data){
        if(_finish == _end_of_storage){
            reserve(capacity() == 0 ? 1 : capacity() * 2);
        }

        *_finish = data;
        ++_finish;
    }

    void pop_back() {
        --_finish;
    }

    void print() {
        size_t size = _finish - _start;
        for (size_t i = 0; i < size; i++)
        {
            std::cout << _start[i] << " ";
        }
        std::cout << std::endl;
        
    }

    void swap(Vector<T>& v){
        std::swap(_start,v._start);
        std::swap(_finish,v._finish);
        std::swap(_end_of_storage,v._end_of_storage);
    }

    iterator begin() {return _start;}
    iterator end() {return _finish;}
    const_iterator begin() const{ return _start;}
    const_iterator end() const{return _finish;}

    size_t size() const { return _finish - _start;}
    size_t capacity() const {  return _end_of_storage - _start;}
    T& operator[](size_t pos){ return _start[pos]; }
    const T& operator[](size_t pos) const{ return _start[pos]; }
    Vector<T>& operator=(const Vector<T> v){
        swap(v);
        return *this;
    }

    T& at(size_t pos){
        if(pos >= size()){
            throw std::out_of_range("vector::at");
        }
        return _start[pos];
    }
};

}   // namespace stl
}   // namespace lyj
