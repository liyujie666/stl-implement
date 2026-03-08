#include "thread_pool.h"
#include "unique_ptr.h"
#include "shared_ptr.h"
#include "vector.h"
#include <iostream>
#include <chrono>


using namespace lyj;
using namespace lyj::ptr;
using namespace lyj::stl;

class TestResource {
    public:
        explicit TestResource(int id) : id(id) {
            std::cout << "TestResource #" << id << " created\n";
        }
     
        ~TestResource() {
            std::cout << "TestResource #" << id << " destroyed\n";
        }
     
        void print() const {
            std::cout << "Accessing resource #" << id << "\n";
        }
     
    private:
        int id;
};

void testUniquePtr(){
    std::cout << "\n=== 测试1: 基础功能与自动释放 ===" << std::endl;
    {
        unique_ptr<TestResource> p1(new TestResource(1));

        assert(p1 && "指针应该为非空");
        // 测试*()
        (*p1).print();
        // 测试->()
        p1->print();

        std::cout << "离开作用域，应自动释放资源..." << std::endl;
    }

    std::cout << "\n=== 测试2: 移动语义 ===" << std::endl;
    {
        unique_ptr<TestResource> p1(new TestResource(2));
        unique_ptr<TestResource> p2 = std::move(p1);

        assert(!p1 && "移动后原指针应为空");
        assert(p2 && "新指针应接管资源");
        std::cout << "资源所有权已转移至 p2" << std::endl;
 
        unique_ptr<TestResource> p3;
        p3 = std::move(p2);  // 移动赋值
        assert(!p2 && "移动赋值后源指针应为空");
        assert(p3 && "目标指针应接管资源");
        std::cout << "资源所有权再次转移至 p3" << std::endl;
    }

    
    std::cout << "\n=== 测试3: reset() 与 release() ===" << std::endl;
    {
        unique_ptr<TestResource> p(new TestResource(3));

        // 测试 reset()
        p.reset(new TestResource(4));  // 释放旧资源 #3，接管新资源 #4
        p->print();  // 应访问资源 #4
 
        // 测试 release()
        TestResource* raw_ptr = p.release();
        assert(!p && "release()后智能指针应为空");
        std::cout << "已释放所有权，手动管理资源..." << std::endl;
        delete raw_ptr;  // 需手动释放
    }

    std::cout << "\n=== 测试4: 禁止拷贝（编译时验证）===" << std::endl;
    {
        unique_ptr<TestResource> p1(new TestResource(5));
        // unique_ptr<TestResource> p2 = p1;  // 应产生编译错误：尝试拷贝构造
        // unique_ptr<TestResource> p3;
        // p3 = p1;                           // 应产生编译错误：尝试拷贝赋值
 
        std::cout << "拷贝操作被正确禁止（未使用注释代码时正常编译）" << std::endl;
    }

    std::cout << "\n=== 测试5: 布尔转换验证 ===" << std::endl;
    {
        unique_ptr<TestResource> p1(new TestResource(6));
        unique_ptr<TestResource> p2;
 
        if (p1) {
            std::cout << "p1 有效（布尔转换正确）" << std::endl;
        }
 
        if (!p2) {
            std::cout << "p2 无效（布尔转换正确）" << std::endl;
        }
    }
 
    std::cout << "\n所有测试通过！" << std::endl;

}


class TestObject {
    public:
        TestObject(int id) : id(id) {
            std::cout << "TestObject[" << id << "] created\n";
        }
        ~TestObject() {
            std::cout << "TestObject[" << id << "] destroyed\n";
        }
        void log() const {
            std::cout << "Accessing object " << id << "\n";
        }
    private:
        int id;
    
};

void testshared_ptr(){
    // 测试1：基础构造与析构
    std::cout << "=== Test 1: Basic Lifecycle ===\n";
    {
        shared_ptr<TestObject> p1(new TestObject(1));
        std::cout << "p1 use_count: " << p1.use_count() << "\n"; // 1
    } // 自动销毁

    // 测试2：拷贝语义
    std::cout << "\n=== Test 2: Copy Semantics ===\n";
    {
        shared_ptr<TestObject> p1(new TestObject(2));
        auto p2 = p1; // 拷贝构造
        p1->log();    // 访问对象
        std::cout << "p1/p2 use_count: "
            << p1.use_count() << "/" << p2.use_count() << "\n"; // 2/2

        shared_ptr<TestObject> p3;
        p3 = p2; // 拷贝赋值
        std::cout << "p1/p2/p3 use_count: "
            << p1.use_count() << "/" << p2.use_count()
            << "/" << p3.use_count() << "\n"; // 3/3/3
    } // 所有指针离开作用域，对象销毁

    // 测试3：移动语义
    std::cout << "\n=== Test 3: Move Semantics ===\n";
    {
        shared_ptr<TestObject> p1(new TestObject(3));
        auto p2 = std::move(p1); // 移动构造
        std::cout << "p1 valid? " << (p1 ? "yes" : "no") << "\n"; // no
        std::cout << "p2 use_count: " << p2.use_count() << "\n"; // 1

        shared_ptr<TestObject> p3;
        p3 = std::move(p2); // 移动赋值
        std::cout << "p2 valid? " << (p2 ? "yes" : "no") << "\n"; // no
        p3->log();
    }

    // 测试4：reset() 和线程安全
    std::cout << "\n=== Test 4: reset() & Thread Safety ===\n";
    {
        shared_ptr<TestObject> p1(new TestObject(4));
        p1.reset(new TestObject(5)); // 重置（先销毁4，再接管5）
        std::cout << "p1 use_count: " << p1.use_count() << "\n"; // 1
    }

    std::cout << "\nAll tests passed!\n";

}


void testThreadPool(){
    ThreadPool pool(2, 8); // 最小2线程，按需扩容到 8

    // 提交一些任务并收集 future
    std::vector<std::future<int>> futs;
    for (int i = 0; i < 16; ++i) {
        futs.push_back(pool.submit([i]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            return i * i;
        }));
    }

    for (auto &f : futs) {
        std::cout << f.get() << "\n";
    }

    pool.shutdown(); 

    std::cout << "done\n";
}

void testVector(){
    {
        std::cout << "\n=== Test 1: push_back() & pop_back() ===\n";
        Vector<int> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);
        v1.push_back(4);
        v1.print();
        v1.pop_back();
        v1.print();

        std::cout << "\n=== Test 1: success ===\n";
    }

    // 测试构造函数
    {
        std::cout << "\n=== Test 2: 拷贝构造函数 ===\n";
        Vector<int> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);
        v1.push_back(4);
        Vector<int> v2(v1);
        v2.print();

        std::cout << "\n=== Test 2: 迭代器构造函数 ===\n";
        Vector<int> v3(v2.begin(), v2.end());
        v3.print();

        std::cout << "\n=== Test 2: 有参构造函数 ===\n";
        Vector<int> v4(5, 1);
        v4.print();

        std::cout << "\n=== Test 2: success ===\n";
    }

    // 测试扩容
    {
        std::cout << "\n=== Test 3: reserve() ===\n";
        Vector<int> v1;
        v1.push_back(1);
        v1.push_back(2);
        v1.push_back(3);
        v1.push_back(4);

        std::cout << "v1 size = " << v1.size() << std::endl;
        std::cout << "v1 capacity = " << v1.capacity() << std::endl;

        std::cout << "\n=== 扩容: size < n < capacity ===\n";
        //v1.reserve()
    }
}


int main() {
    
    //testUniquePtr();
    //testshared_ptr();
    testVector();
    return 0;
}
