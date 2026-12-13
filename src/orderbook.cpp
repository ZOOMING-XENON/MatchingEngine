#include "orderbook.h"


bool precheck_FOK(ORDER order,ORDER_BOOK& Maker){
    Price p = order.price;
    const auto& levels = Maker.levels();
    
    if(order.direction==DIRECTION::Ask){
        // 查找Maker bid中比p价格高的总数
        Quantity sum = Quantity(0);
        auto it = levels.begin();
        for(;it!=levels.end();it++){
            PRICE_LEVEL level = it->second;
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
            PRICE_LEVEL level = it->second;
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
                case TYPE::GTC :
                    MYCOUT<<"GTC add to Taker"<<std::endl;
                    auto pos = Taker.add(order);
                    if(pos==std::nullopt) MYCOUT<<"GTC error"<<std::endl;
                    else this->location.emplace(order.order_id,*pos);//*pos 解的是 optional 这一层
                    break;
            }
            return order.quantity==initial_quantity?SUBMIT_RESULT::NOT_MATCHED : SUBMIT_RESULT::PARTLY_MATCHED;

        }
        // 若存在可交易订单
        PRICE_LEVEL tradable_level = maker_levels.begin()->second;
        Quantity best_maker_q = tradable_level.order_list.front().quantity;
        if(best_maker_q==order.quantity){
            // 删除maker里面的order，甚至整个level；order本身完成交易可以直接抛弃
            MYCOUT<<"[TRADE] "<<order.order_id<<"|AMOUNT: "<<order.quantity<<std::endl;
            Maker.trade(order,order.quantity);//必须要删除这个maker里面交易完全的部分
            break; //完成交易
        }else if(best_maker_q>order.quantity){
            // maker order数量修改;order直接抛弃
            MYCOUT<<"[TRADE] "<<order.order_id<<"|AMOUNT: "<<order.quantity<<std::endl;
            Maker.trade(order,order.quantity);
            break; //完成交易
        }else if(best_maker_q<order.quantity){
            // 删除maker里面的order，甚至整个level；order本身数量修改，continue;
            MYCOUT<<"[TRADE] "<<order.order_id<<"|AMOUNT: "<<best_maker_q<<std::endl;
            Maker.trade(order,best_maker_q);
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