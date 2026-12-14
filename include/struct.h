#pragma once
#include<cstdint>
#include<vector>
#include<string>
#include<list>
#include<map>
#include<optional>
// 发现从软件构造上来讲，结构体会放在.h文件里面存储，这样主文件include一下就可以识别
// 但是一般不把结构体放在.cpp中，因为有的函数需要使用结构体输入输出，在.h中必然需要重新定义一遍，这样会造成重复定义
using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderID = std::string;

enum class DIRECTION{Ask,Bid};
enum class TYPE{GTC,IOC,FOK};
// 这种状态变量可以代替原有的void传递出更多的信息
enum class SUBMIT_RESULT{FULLY_MATCHED,PARTLY_MATCHED,NOT_MATCHED};
enum class CANCEL_RESULT{CANCEL_SUCCESS, CANCEL_FAIL};
enum class MODIFY_RESULT{CANCEL, NOT_FIND, STAY_ORDER, MOVE_TO_TAIL, SUBMIT_AGAIN, NOT_ALLOWED,UNCHANGED,ERROR};
//enum class ADD_RESULT{ADD_SUCCESS, ADD_FAIL};
enum class TRADE_RESULT{TRADE_SUCCESS,TRADE_FAIL};
enum class DELETE_CHOICE{DELETE,NOT_DELETE};


struct PriceCompare {
    DIRECTION side;

    bool operator()(Price lhs, Price rhs) const {
        return side == DIRECTION::Ask ? lhs < rhs : lhs > rhs;
    }
};

struct ORDER{
    OrderID order_id;
    TYPE type=TYPE::IOC;
    Price price;
    Quantity quantity;
    DIRECTION direction = DIRECTION::Ask;
};

using OrderQueue = std::list<ORDER>;

struct PRICE_LEVEL{
    Price price;
    OrderQueue order_list;
    Quantity level_total_quantity = 0;

};

class ORDER_BOOK{
private:
    DIRECTION direction = DIRECTION::Ask;
    std::map<Price,PRICE_LEVEL,PriceCompare> level_list; //重点学习这里的PriceCompare比较器构造以及下方的构造函数传参！
public:
    explicit ORDER_BOOK(DIRECTION side = DIRECTION::Ask):direction(side),level_list(PriceCompare{side}){}
    void set_direction(DIRECTION side){
        direction = side;
    }
    auto& levels_mutable() {
        return level_list;
    }
    const auto& levels() const {
        return level_list;
    }

    /**
     * 统一的添加订单接口
     * 同时需要维护每个档位总数，返回location的itorator
     */
    std::optional<OrderQueue::iterator> add(const ORDER order){
        if(order.direction!=this->direction) return std::nullopt;//optional 可以没有
        OrderQueue::iterator inserted_order;
        auto it = level_list.find(order.price);
        if(it==level_list.end()){
            //没找到，新建一个新的档位
            auto new_level = level_list.emplace(order.price,PRICE_LEVEL{order.price,{order},order.quantity}).first;//这里还顺便维护了价格档位总数量
            //这个emplace的first返回迭代器，second是一个bool反映插入是否成功
            //同时add还要负责给每个level维护level_total
            inserted_order = new_level->second.order_list.begin();
        }else{
            //找到了，则直接插入
            auto& level = it->second;
            inserted_order = level.order_list.insert(level.order_list.end(),order);
            it->second.level_total_quantity += order.quantity;

        }
        return inserted_order;
    }

    /**
     * 该方法会组织主动order的数量变化，被动Maker数量变化，被动Maker被吃完删除的操作
     */
    TRADE_RESULT trade(ORDER& order,Quantity quantity){
        auto level_it = level_list.begin();
        if(level_it == level_list.end()||level_it->second.order_list.empty()) return TRADE_RESULT::TRADE_FAIL;
        auto& level = level_it->second;
        auto& maker_order = level.order_list.front();

        if(quantity<=0 ||quantity>order.quantity||quantity>maker_order.quantity) return TRADE_RESULT::TRADE_FAIL;
        order.quantity-=quantity;
        maker_order.quantity -= quantity;
        level.level_total_quantity -= quantity;


        if(maker_order.quantity==0){
            level.order_list.pop_front();
            if(level.order_list.empty()) level_list.erase(level_it);
        }
        return TRADE_RESULT::TRADE_SUCCESS;
    }
    

};
using ORDER_LOCATION = OrderQueue::iterator;







