#include "cancel.h"
#define IGNORE_COUT
void _cancel(ORDER& order, ORDER_BOOK& Ask, ORDER_BOOK& Bid){
    std::string id = order.order_id;
    Price p = order.price;
    ORDER_BOOK& book = order.direction==DIRECTION::Ask? Ask : Bid;
    ORDER_BOOK::itorator it = book.price_level.begin();
    for(;it!=book.price_level.end();it++){
        PRICE_LEVEL* level = *it;
        Price temp_p = level->price;
        if(temp_p!=p) continue;
        //找到价格档位
        auto o = level->order_list.begin();
        for(;o!=level->order_list.end();o++){
            //检索到id，进行删除
            ORDER* o_temp = *o;
            if(o_temp->order_id!=id) continue;
            level->order_list.erase(o);
            #ifndef IGNORE_COUT
            std::cout<<"erase:"<<id<<std::endl;
            #endif
            if(level->order_list.empty()){
                book.price_level.erase(it);
            }
            return;
        }

    }
    #ifndef IGNORE_COUT
    std::cout<<"[cancel faliure]: order_id "<<id<<std::endl;
    #endif
    return;
}