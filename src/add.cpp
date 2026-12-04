#include "add.h"
void _add(ORDER order, ORDER_BOOK& book){
    if(order.direction!=book.direction){
        std::cerr<<"wrong insert type for _add";
        return;
    }
    // situation 1: exist order.price in book.price_level;
    Price order_p = order.price;
    ORDER_BOOK::const_itorator it = book.price_level.begin();
    for(;it != book.price_level.end();it++){
        PRICE_LEVEL* temp = *it;
        Price temp_p = temp->price;
        if(order_p==temp_p){
            temp->order_list.push_back(new ORDER(order));
            return;
        };
    }
    // situation 2: 若找不到这个价格，则需要单开一个pricelevel
    if(it==book.price_level.end()){
        PRICE_LEVEL* new_level = new PRICE_LEVEL;
        new_level->price = order_p;
        new_level->order_list.push_back(new ORDER(order));
        //book.price_level中插入这个new_level，为了避免插入后打乱顺序，我们采用遍历后插入的方式
        auto pos = book.price_level.begin();
        // 找到应该插入的位置
        if(order.direction==DIRECTION::Ask){//卖单插入
            while (pos != book.price_level.end()) {
                if ((*pos)->price > order_p) break;
                pos++;
            }
            // 插入,注意，这是指在迭代器 pos 指向的位置之前插入 new_level。
            book.price_level.insert(pos, new_level);
        }else{//买单插入
            while (pos != book.price_level.end()) {
                if ((*pos)->price < order_p) break;
                pos++;
            }
            // 插入,注意，这是指在迭代器 pos 指向的位置之前插入 new_level。
            book.price_level.insert(pos, new_level);
        }
    }
    return ;
        
        
}