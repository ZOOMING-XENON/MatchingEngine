#include "utils.h"
void print_book(ORDER_BOOK book){
    for(PRICE_LEVEL* p :book.price_level){
        std::cout<<"Level Price is:"<<p->price<<std::endl;
        for(ORDER* o:p->order_list){
            std::string direction_string = o->direction==DIRECTION::Ask? "Ask":"Bid";
            std::cout<<o->order_id<<" "<<o->price<<" "<<o->quantity<<" "<<direction_string<<std::endl;
        }
        std::cout<<std::string(30,'-')<<std::endl;
    }
}
bool cmp_decending(PRICE_LEVEL* a, PRICE_LEVEL* b){
    return a->price>b->price;
}
bool cmp_ascending(PRICE_LEVEL* a, PRICE_LEVEL* b){
    return a->price<b->price;
}
/*
返回排在第一个的价格，对于ask就是best ask对于bid就是best bid
*/
Price find_best(ORDER_BOOK& book){
    Price result = 0;
    if(book.price_level.empty()) return Price(-1); //表示出错
    result = book.price_level[0]->price;
    return result;
}
bool _calculate_and_judge_tradable_quantity(ORDER order,ORDER_BOOK& book){
    assert(order.direction!=book.direction);//一般是进来ask单，判断是否打bid，或者进来bid单，判断是否打ask
    Price p = order.price;
    ORDER_BOOK::const_itorator it = book.price_level.begin();
    if(order.direction==DIRECTION::Ask){
        // 查找bid中比p价格高的总数
        Quantity sum = Quantity(0);
        for(;it!=book.price_level.end();it++){
            PRICE_LEVEL* level = *it;
            if(level->price<p){
                break;
            }else{
                //统计符合要求的这一层的总数量
                Quantity level_sum = 0;
                for(ORDER* o: level->order_list){
                    level_sum+=o->quantity;
                }
                sum+=level_sum;
            }
            // 剪枝
            if(sum>order.quantity) return true;
        }
        return sum>order.quantity;
    }else if(order.direction==DIRECTION::Bid){
        // 查找ask中比p价格低的总数
        Quantity sum = Quantity(0);
        for(;it!=book.price_level.end();it++){
            PRICE_LEVEL* level = *it;
            if(level->price>p){
                break;
            }else{
                //统计符合要求的这一层的总数量
                Quantity level_sum = 0;
                for(ORDER* o: level->order_list){
                    level_sum+=o->quantity;
                }
                sum+=level_sum;
            }
            // 剪枝
            if(sum>order.quantity) return true;
        }
        return sum>order.quantity;
    }else{
        std::cerr<<"error in _calculate_and_judge_tradable_quantity"<<std::endl;
        std::exit(EXIT_FAILURE);
    }
    return false;
}