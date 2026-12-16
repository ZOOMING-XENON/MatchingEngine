#ifndef THREAD_POOL_HPP
#define THREAD_POOL_HPP

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {
public:
    ThreadPool(int thread_nums);//构造函数
    //添加任务到队列
    template <typename F, typename... Arg>
    auto enques(F&& f, Arg&&... arg)
        -> std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Arg>...>>;
    /**
     * &&万能引用
     * auto function(..) ->type ;类型后置，这样子比较优雅，因为有时候类型太长了
     * 疑问1：这个future是什么？
     * 疑问2：这里非要用result_of吗 用decltype可以吗
     */
    //析构函数
    ~ThreadPool();

private:
    void worker();
    void stop_and_join();
    bool isstop;
    std::condition_variable cv; // 条件变量
    std::mutex mtx; // 互斥锁
    std::vector<std::thread> workers; //线程池
    std::queue<std::function<void()>> myque; // 任务队列
};

//构造函数
//为什么要使用inline：- 定义放在 .h 里，写在类的外面。 如果多个 .cpp 都包含这个头文件，每个 .cpp 编译时都会看到一份析构函数的定义。inline 允许这些编译单元拥有相同的定义。省掉它通常会在链接时遇到“重复定义”错误。
inline ThreadPool::ThreadPool(int thread_nums) : isstop(false) {
    if (thread_nums <= 0) {
        throw std::invalid_argument("thread count must be positive");
    }

    workers.reserve(static_cast<std::size_t>(thread_nums));
    try {
        for (int i = 0; i < thread_nums; ++i) {//疑问4：为什么要使用size_t,是因为平台无关吗，size_t一般是多少字节的，是不是和int本质上一样
            workers.emplace_back([this] { this->worker(); });
        }
    } catch (...) {//catch (...) 是 C++ 的兜底异常处理。三个点表示，无论前面的 try 块抛出什么类型的 C++ 异常，这个 catch 都能接住。
        stop_and_join();
        throw;
    }
  
}

//析构函数
inline ThreadPool::~ThreadPool() {
    stop_and_join();
}

inline void ThreadPool::stop_and_join() {
    //更改停止标识
    {
        std::lock_guard<std::mutex> lock(mtx);
        isstop = true;
    }//这里面一个大括号代表一个作用域，锁就在这个作用域中起到效果
    //通知所有阻塞中的线程
    cv.notify_all();/**疑问3：什么是信息量 */
    //确保线程执行完成
    for (std::thread& onethread : workers) {
        onethread.join();//加入到主线程
    }
}

//添加任务
template <typename F, typename... Arg>
auto ThreadPool::enques(F&& f, Arg&&... arg)
    -> std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Arg>...>> {
    //定义f执行后类型
    using functype = std::invoke_result_t<std::decay_t<F>, std::decay_t<Arg>...>;
    //获取一个只能指针，指向一个被包装为functype()的task
    auto task = std::make_shared<std::packaged_task<functype()>>(
        [callable = std::forward<F>(f),
         args = std::tuple<std::decay_t<Arg>...>(std::forward<Arg>(arg)...)]() mutable -> functype {
            return std::apply(std::move(callable), std::move(args));
        }
    );//疑问5：这里面的functype不是类似int/double这样子的类型吗，functype()是什么
    //疑问6：什么是make_shared什么是智能指针
    //疑问7：这里的bind，forward<F>(f)都是什么呀，我不懂template也不懂这些传参
    //疑问8：这里...是什么，前面代码也出现过，package_task是什么
    //疑问9：教程上说这一句是把用户传进来的函数包装成为了返回void函数样式的函数,并且用共享指针封装

    //获得future
    std::future<functype> rsfuture = task->get_future();
    //就昂任务添加到队列
    {
        std::lock_guard<std::mutex> lockguard(mtx);
        //疑问10：这里的lock_guard也是一种锁吗，和上面的unique_lock有什么区别
        if (isstop) {
            throw std::runtime_error("[error] ThreadPool is stopped");
        }

        //将任务添加到队列
        myque.emplace([task] {
            (*task)();
        });
        //疑问11：这里插入的东西到底是什么
    }

    //通知线程去执行任务
    cv.notify_one();
    //疑问12：这里面的notify_one又是什么

    //返回future
    return rsfuture;
}

//每个具体的工作任务
inline void ThreadPool::worker() {
    while (true) {
        //定义任务
        std::function<void()> task;
        //从队列中取得一个任务
        {
            std::unique_lock<std::mutex> lock(mtx);

            cv.wait(lock, [this] { return this->isstop || !this->myque.empty(); });//疑问12，这个cv是什么，它在wait什么
            if (isstop && myque.empty()) {
                return;
            }
            task = std::move(this->myque.front());//疑问13 这里面的move是什么意思
            this->myque.pop();
        }
        //执行任务
        task();
    }
}

#endif
