#include "orderbook.h"
#include "debug.h"

#include <cstdlib>


bool precheck_FOK(ORDER order,ORDER_BOOK& Maker){
    Price p = order.price;
    const auto& levels = Maker.levels();
    
    if(order.direction==DIRECTION::Ask){
        // 查找Maker bid中比p价格高的总数
        Quantity sum = Quantity(0);
        auto it = levels.begin();
        for(;it!=levels.end();it++){
            const PRICE_LEVEL& level = it->second;
            if(level.price<p) break;
            else sum+=level.level_total_quantity;
            if(sum>=order.quantity) return true;//剪枝
        }
        return sum>=order.quantity;
    }else if(order.direction==DIRECTION::Bid){
        // 查找Maker中比p价格低的总数
        Quantity sum = Quantity(0);
        auto it = levels.begin();
        for(;it!=levels.end();it++){
            const PRICE_LEVEL& level = it->second;
            if(level.price>p) break;
            else sum+=level.level_total_quantity;
            if(sum>=order.quantity) return true;
        }
        return sum>=order.quantity;
    }else{
        MYCOUT<<"error in precheck_FOK"<<std::endl;
        std::exit(EXIT_FAILURE);
    }

    return false;
}



SUBMIT_RESULT OrderBook::submit(ORDER order){
    if (location.find(order.order_id) != location.end()) {
        return SUBMIT_RESULT::NOT_MATCHED;
    }

    //Maker 理解为被动成交方，Taker 理解为主动成交方
    ORDER_BOOK& Taker = order.direction == DIRECTION::Ask ? ASK : BID;
    ORDER_BOOK& Maker = order.direction == DIRECTION::Ask ? BID : ASK;
    // check Maker 里面有没有可以交易的
    // 先处理FOK
    if(order.type==TYPE::FOK){
        bool fok_ok =precheck_FOK(order,Maker);
        if(fok_ok){
            MYCOUT<<"[FOK check] OK"<<std::endl;
        }else{
            MYCOUT<<"[FOK check] Not enough tradable orders"<<std::endl;
            MYCOUT<<"abort matching order_id:"<<order.order_id<<std::endl;
            return SUBMIT_RESULT::NOT_MATCHED;
        }
    }

    // 撮合逻辑
    const Quantity initial_quantity = order.quantity;
    const auto& maker_levels = Maker.levels();
    while(order.quantity>0){
        
        auto it = maker_levels.begin();
        bool can_trade = (it != maker_levels.end()) &&
        (order.direction == DIRECTION::Ask
            ? order.price <= it->first
            : order.price >= it->first);
        // 先判断是不是Maker有单，且价格可撮合，如果不是则根据order种类操作挂单
        if(!can_trade){ //挂单
            // 说明这个order找不到被动成交方，需要根据order的类型相应处理
            switch(order.type){
                case TYPE::IOC :
                    MYCOUT<<"IOC cancel"<<std::endl;
                    break;
                case TYPE::FOK :
                    MYCOUT<<"FOK cancel"<<std::endl;
                    break;
                case TYPE::GTC : {
                    MYCOUT<<"GTC add to Taker"<<std::endl;
                    auto entry = location.try_emplace(order.order_id).first;
                    try {
                        if (const auto pos = Taker.add(order)) {
                            entry->second = *pos;
                            break;
                        }
                    } catch (...) {
                        location.erase(entry);
                        throw;
                    }
                    location.erase(entry);
                    MYCOUT<<"GTC error"<<std::endl;
                    break;
                }
            }
            return order.quantity==initial_quantity?SUBMIT_RESULT::NOT_MATCHED : SUBMIT_RESULT::PARTLY_MATCHED;

        }
        // 若存在可交易订单
        const PRICE_LEVEL& tradable_level = maker_levels.begin()->second;
        Quantity best_maker_q = tradable_level.order_list.front().quantity;
        const OrderID maker_id = tradable_level.order_list.front().order_id;
        if(best_maker_q==order.quantity){
            // 删除maker里面的order，甚至整个level；order本身完成交易可以直接抛弃
            MYCOUT<<"[TRADE] "<<order.order_id<<"|AMOUNT: "<<order.quantity<<std::endl;
            if(Maker.trade(order,order.quantity)==TRADE_RESULT::TRADE_SUCCESS){
                location.erase(maker_id);//一定要记得消除映射关系
            }
            break; //完成交易
        }else if(best_maker_q>order.quantity){
            // maker order数量修改;order直接抛弃
            MYCOUT<<"[TRADE] "<<order.order_id<<"|AMOUNT: "<<order.quantity<<std::endl;
            Maker.trade(order,order.quantity);
            break; //完成交易
        }else if(best_maker_q<order.quantity){
            // 删除maker里面的order，甚至整个level；order本身数量修改，continue;
            MYCOUT<<"[TRADE] "<<order.order_id<<"|AMOUNT: "<<best_maker_q<<std::endl;
            if(Maker.trade(order,best_maker_q)==TRADE_RESULT::TRADE_SUCCESS){
                location.erase(maker_id);//一定要记得消除映射关系
            }
        }else{
            MYCOUT<<"unknown error occurs in SUBMIT"<<std::endl;
            std::exit(EXIT_FAILURE);
        }
    }
    return SUBMIT_RESULT::FULLY_MATCHED;
}



CANCEL_RESULT OrderBook::cancel(OrderID id){
    auto entry = location.find(id); //返回一个iterator
    if(entry == location.end()) return CANCEL_RESULT::CANCEL_FAIL;//虽然unordered_map支持迭代器，但是迭代器遍历时无序的，但是依然可以使用end()搭配find()来使用
    ORDER_LOCATION pos = entry->second;
    ORDER_BOOK& sub_book = (pos->direction==DIRECTION::Ask) ? ASK : BID;
    auto& level_pair = sub_book.levels_mutable(); //迭代器不能引用！
    auto level_it = level_pair.find(pos->price);
    if(level_it == level_pair.end()) return CANCEL_RESULT::CANCEL_FAIL;
    PRICE_LEVEL& level = level_it->second;
    level.level_total_quantity -= pos->quantity;
    level.order_list.erase(pos);
    location.erase(entry);//保存的映射关系也要对应删除
    if(level.order_list.empty()){
        level_pair.erase(level_it);
    }
    return CANCEL_RESULT::CANCEL_SUCCESS;
}

MODIFY_RESULT OrderBook::modify(OrderID id, Price price, Quantity quantity){
    // step1 找出order
    // step2 判断类型
    // step3 不同类型调用不同cancel，或者add之类的
    //illegal modification
    if(price<0||quantity<0) return MODIFY_RESULT::NOT_ALLOWED;
    auto entry = location.find(id);
    if(entry == location.end()) return MODIFY_RESULT::NOT_FIND;
    ORDER_LOCATION pos = entry->second;
    ORDER& order = *pos;
    ORDER_BOOK& sub_book = (pos->direction==DIRECTION::Ask) ? ASK : BID;
    auto& level_pair = sub_book.levels_mutable(); //迭代器不能引用！
    auto level_it = level_pair.find(pos->price);
    PRICE_LEVEL& level = level_it->second;

    bool CANCEL = (quantity==0);
    bool DECREASE_QUANTITY = (price ==order.price) && (quantity < order.quantity);
    bool INCREASE_QUANTITY = (price ==order.price) && (quantity > order.quantity);
    bool MODIFY_PRICE = (price!=order.price);

    if(CANCEL){
        CANCEL_RESULT result = cancel(id);//这里需不需要加this来告诉cancel自己的对象是谁？回答，不需要，都是OrderBook的非静态成员函数，都是对当前对象有效
        if(result == CANCEL_RESULT::CANCEL_SUCCESS){
            return MODIFY_RESULT::CANCEL;
        }else{
            return MODIFY_RESULT::ERROR;
        }
    }else if(DECREASE_QUANTITY){ 
        const Quantity delta = order.quantity - quantity;
        level.level_total_quantity -= delta;
        pos->quantity = quantity;//减少购买量不用重新排队
        return MODIFY_RESULT::STAY_ORDER;
    }else if(INCREASE_QUANTITY){
        //这里之后应该要变成原子操作才行，怎么加？
        const Quantity delta = quantity - order.quantity;
        level.level_total_quantity += delta;
        order.quantity = quantity;
        //直接用list<T>::splice函数调整位置
        level.order_list.splice(level.order_list.end(),level.order_list,pos);
        return MODIFY_RESULT::MOVE_TO_TAIL;
    }else if(MODIFY_PRICE){
        //先copy一份
        ORDER new_order = order;
        new_order.price = price;
        new_order.quantity = quantity;
        this->cancel(id);
        this->submit(new_order);
        return MODIFY_RESULT::SUBMIT_AGAIN;
    }else{
        return MODIFY_RESULT::UNCHANGED;
    }
    
    return MODIFY_RESULT::ERROR;

}
