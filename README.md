# Matching Engine From Scratch
这个仓库主要有以下作用：
1. 学习matching engine底层实现机制
2. 学习大型c++项目编写方式，深入理解CICD，DDD，SOLID等开发方式，提升动手能力
3. 学习项目管理，充分运用git
4. 深入理解计算机系统，如何实现高并发，低延迟并且保证系统稳定性
进阶要求：我看到了一个帖子https://segmentfault.com/a/1190000047559779 这个里面有更现代化的技术栈，但是目前先不考虑

# 当前CMake的方法
```cmd
cmake -S . -B build          # 生成构建文件（只需第一次，或改了 CMakeLists 后）
cmake --build build         # 编译
ctest --test-dir build --output-on-failure   # 运行测试
```
---
# 阶段一小结：
实现方式vector，增加使用insert，删除使用erase，没有优化搜索（全部是itorator迭代），本身排序流程：在load里面是先load然后调用sort简单粗暴，在submit里面则是使用遍历找合适位置然后insert的方式
## 数据结构概览
```cpp
using Price = std::int64_t;
using Quantity = std::int64_t;
enum class DIRECTION{Ask,Bid};
enum class TYPE{GTC,IOC,FOK};
struct ORDER{
    std::string order_id;
    TYPE type=TYPE::IOC;
    Price price;
    Quantity quantity;
    DIRECTION direction = DIRECTION::Ask;
};
struct PRICE_LEVEL{
    Price price;
    std::vector<ORDER*> order_list;

};
struct ORDER_BOOK{
    DIRECTION direction = DIRECTION::Ask;
    std::vector<PRICE_LEVEL*> price_level;
    using const_itorator = std::vector<PRICE_LEVEL*>::const_iterator;
    using itorator = std::vector<PRICE_LEVEL*>::iterator;
};
```

## 功能描述
loader支持读入csv的内容，自动排序存入ORDER_BOOK结构体中
submit支持提交新单并且实时撮合
cancel支持撤单

## 性能统计
测试模块设计
```
MatchingEngine/
  ├── CMakeLists.txt
  ├── include/
  ├── src/
  ├── test/
  └── bench/
      ├── CMakeLists.txt
      ├── bench_engine.cpp 测试运行的逻辑
      ├── workloads.h 场景配置
      └── workloads.cpp 按照配置生成初始挂单和请求序列
```
基线设计与数据集准备：
测试平台以及方法：
benchmark的编译：
```
  cmake -S . -B build
  cmake --build build --target bench_engine
  .\build\bench\bench_engine.exe
```

## 测试设计
测试文件分别为test\e2e 以及 test\unit，二者对应端到端的整体测试和单元测试：

## 还需要完成
1. 设计测试基线，记录当前的性能表现
2. 完善测试代码和cases，实现CI，部署github
3. 搞清楚下一阶段优化目标是什么
4. 加强安全性和规范性，例如设计模式，const，static等的使用，以及面向对象的编程方式

## 发现的问题
1. 现在的逻辑还需要loader，但是无论是读入csv（加一个adapter衔接submit）还是撮合，似乎只用submit就足够了


