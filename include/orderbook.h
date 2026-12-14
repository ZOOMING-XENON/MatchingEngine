#pragma once // 防止重复编译
#include "struct.h"
#include "submit.h"
#include "debug.h"
#include <cstdlib>
#include<unordered_map>
class OrderBook{ //Class 和 Struct的唯一区别在于class默认是private，struct默认是public的
public:
    SUBMIT_RESULT submit(ORDER order);//重构一下，只用传入总表信息即可
    CANCEL_RESULT cancel(OrderID id);
    MODIFY_RESULT modify(OrderID id, Price price, Quantity quantity);

    const auto& levels(DIRECTION side) const {
        return (side == DIRECTION::Ask ? ASK : BID).levels();
    }// 方便取出level_list
    const PRICE_LEVEL NOT_VALID_LEVEL{-1,{}};
    const auto& sub_book(DIRECTION side) const {
        return (side == DIRECTION::Ask ? ASK : BID);
    }
    OrderBook() = default;//构造函数，后续可重载拓展
private:
    ORDER_BOOK ASK{DIRECTION::Ask};
    ORDER_BOOK BID{DIRECTION::Bid};
    std::unordered_map<OrderID,ORDER_LOCATION> location;
};
