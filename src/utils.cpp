#include "utils.h"
void print_book(ORDER_BOOK book){
    std::string book_type = book.direction == DIRECTION::Ask?"Ask":"Bid";

    if(book.price_level.empty()){
        std::cout<<std::string(57,'=')<<std::endl;
        std::cout<<book_type<<": empty"<<std::endl;
        std::cout<<std::string(57,'=')<<std::endl;
        return;
    }
    std::cout<<std::string(24,'=')<<"begin "<<book_type<<std::string(24,'=')<<std::endl;
    for(PRICE_LEVEL* p :book.price_level){
        std::cout<<"|Level:"<<p->price<<"|"<<std::endl;
        std::cout<<"|order_id     "<<"type     "<<"price     "<<"quantity     "<<"direction|"<<std::endl;
        for(ORDER* o:p->order_list){
            std::string direction_string = o->direction==DIRECTION::Ask? "Ask":"Bid";
            std::string type_string = o->type==TYPE::FOK?"FOK":o->type==TYPE::GTC?"GTC":"IOC";
            std::cout<<"|"<<o->order_id<<"            "<<type_string<<"      "<<o->price<<"     "<<o->quantity<<"           "<<direction_string<<std::endl;
        }
        //std::cout<<std::string(30,'-')<<std::endl;
    }
    std::cout<<std::string(27,'=')<<"end"<<std::string(27,'=')<<std::endl;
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
            if(sum>=order.quantity) return true;
        }
        return sum>=order.quantity;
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
            if(sum>=order.quantity) return true;
        }
        return sum>=order.quantity;
    }else{
        std::cerr<<"error in _calculate_and_judge_tradable_quantity"<<std::endl;
        std::exit(EXIT_FAILURE);
    }
    return false;
}

void print_trade(ORDER pos_side, ORDER neg_side, Quantity q){
    Price p = neg_side.price;//经典撮合机制中，成交价格一般是被动方挂单价格
    std::string pos_side_type = pos_side.type == TYPE::FOK?"FOK":pos_side.type==TYPE::GTC?"GTC":"IOC";
    if(pos_side.direction==DIRECTION::Bid){//order是买单
        std::cout<<"[successful trade]: "<<pos_side.order_id<<"("<<pos_side_type<<")"<<" buy "<<q<<" shares from "<<neg_side.order_id<<" at "<<p/100<<" RMB"<<std::endl;
    }else if(pos_side.direction==DIRECTION::Ask){
        std::cout<<"[successful trade]: "<<pos_side.order_id<<"("<<pos_side_type<<")"<<" sell "<<q<<" shares to "<<neg_side.order_id<<" at "<<p/100<<" RMB"<<std::endl; 
    }else{
        std::cerr<<"error occurs in print_trade"<<std::endl;
        std::exit(EXIT_FAILURE);
    }
    return ;
}

