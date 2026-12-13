#include "submit.h"
#include "utils.h"
#define IGNORE_COUT
#include "orderbook.h"


//======================utils=============================
PRICE_LEVEL* find_tradable_level(const ORDER& order,ORDER_BOOK& book){
    if(order.direction ==DIRECTION::Ask){
        //进来的是卖单，要找高价买单
        //判定一下传进来的book对不对,对于ask单一定要返回bid订单簿里面的order
        if(book.direction!=DIRECTION::Bid){
            #ifndef IGNORE_COUT
            std::cerr<<"wrong input book for function: ORDER* find_tradable_order(Price order_price,ORDER_BOOK book, DIRECTION order_direction)"<<std::endl;
            return nullptr;
            #endif
        } 
        if(book.price_level.empty()) return nullptr;
        Price best_bid = find_best(book);
        if(order.price>best_bid) return nullptr;//没有可以交易的
        return book.price_level.front();

    }
    if(order.direction ==DIRECTION::Bid){
        //进来的是买单，要找低价卖单
        if(book.direction!=DIRECTION::Ask){
            #ifndef IGNORE_COUT
            std::cerr<<"wrong input book for function: ORDER* find_tradable_order(Price order_price,ORDER_BOOK book, DIRECTION order_direction)"<<std::endl;
            #endif
            return nullptr;
        } 
        if(book.price_level.empty()) return nullptr;
        Price best_ask = find_best(book);
        if(order.price<best_ask) return nullptr;//没有可以交易的
        return book.price_level.front();

    }
    return nullptr;
}

//==========================old version====================
void submit(ORDER order,ORDER_BOOK& Ask,ORDER_BOOK& Bid){
    if(order.direction==DIRECTION::Ask){
        // 进来卖单，要check买的簿Bid
        Price order_price = order.price;
        // 单开一个对于FOK的提前判断
        // 编写一个函数，能够立即计算当前订单余量是否足够这个order，如果够就继续，啥也不用管了，不够就kill
        if(order.type==TYPE::FOK){
            bool fok_ok =  _calculate_and_judge_tradable_quantity(order,Bid);
            if(fok_ok){
                #ifndef IGNORE_COUT
                std::cout<<"[FOK check] OK"<<std::endl;
                #endif
            }else{
                #ifndef IGNORE_COUT
                std::cout<<"[FOK check] Not enough tradable orders"<<std::endl;
                std::cout<<"abort matching order_id:"<<order.order_id<<std::endl;
                #endif
                return;
            }
        }
        while(order.quantity>0){
            PRICE_LEVEL* level = find_tradable_level(order,Bid);
            if(level!=nullptr){
                // 如果这单对手刚好够，就可以结束了
                if(level->order_list.front()->quantity > order.quantity){
                    Quantity q = order.quantity;
                    level->order_list.front()->quantity -= order.quantity;
                    order.quantity = 0;
                    #ifndef IGNORE_COUT
                    print_trade(order,*level->order_list.front(),q);
                    #endif
                }else if(level->order_list.front()->quantity == order.quantity){
                    //特别判断：如果剩余是0则需要删除order甚至整个price level
                    Quantity q = order.quantity;
                    level->order_list.front()->quantity = 0;
                    order.quantity = 0;
                    #ifndef IGNORE_COUT
                    print_trade(order,*level->order_list.front(),q);
                    #endif
                    //删除已经空的order
                    level->order_list.erase(level->order_list.begin());
                    //删掉level里面这个list
                    if(level->order_list.empty()){ 
                        Bid.price_level.erase(Bid.price_level.begin());
                    }
                }else{ // 如果order的数量大于订单簿中的，那就需要删掉一整个订单簿中的order，并且寻找下一个
                    //这个时候 order里面的数量更多
                    Quantity q = level->order_list.front()->quantity;
                    order.quantity -= level->order_list.front()->quantity;
                    level->order_list.front()->quantity = 0;
                    //此时需要处理掉这个已经被吃完的tradable单的vector
                    #ifndef IGNORE_COUT
                    print_trade(order,*level->order_list.front(),q);
                    #endif
                    level->order_list.erase(level->order_list.begin());
                    //删掉level里面这个list
                    if(level->order_list.empty()){ // 如果这个pricelevel已经空了，则需要释放
                        // 还要释放掉这个level
                        Bid.price_level.erase(Bid.price_level.begin());
                    }
                }
            }else{
                //这里的情况是：find_tradable_level返回nullptr表示找不到，
                //但是同时order还剩余数量，因此此时应该把剩余的order加到订单簿里面
                //因为当前是GTC good till cancel，所以可以直接保存order，以后IOC的话可能需要注意，要先mock一下是不是够的，不够就过
                if(order.type==TYPE::IOC){
                    #ifndef IGNORE_COUT
                    std::cout<<"[order type]: IOC"<<std::endl<<"cancel the rest:"<<order.quantity<<" shares"<<std::endl;
                    #endif
                    break;
                }else if(order.type==TYPE::GTC){
                    #ifndef IGNORE_COUT
                    std::cout<<"[order type]: GTC"<<std::endl<<"insert the rest:"<<order.quantity<<" shares to the book"<<std::endl;
                    #endif
                    // 把这单插入到订单簿中
                    _add(order,Ask);//此时order方向是ask，添加到ask订单簿里面
                    break;
                }else{
                    #ifndef IGNORE_COUT
                    std::cerr<<"FOK should be judged before this line";
                    #endif
                }
                
                break;
            }
        }
    }else if(order.direction==DIRECTION::Bid){
         // 进来买单，要check卖的簿Ask
        Price order_price = order.price;
        if(order.type==TYPE::FOK){
            //check Ask订单簿是否有余量
            bool fok_ok =  _calculate_and_judge_tradable_quantity(order,Ask);
            if(fok_ok){
                #ifndef IGNORE_COUT
                std::cout<<"[FOK check] OK"<<std::endl;
                #endif
            }else{
                #ifndef IGNORE_COUT
                std::cout<<"[FOK check] Not enough tradable orders"<<std::endl;
                std::cout<<"abort matching order_id:"<<order.order_id<<std::endl;
                #endif
                return;
            }
        }
        while(order.quantity>0){
            PRICE_LEVEL* level = find_tradable_level(order,Ask);
            if(level!=nullptr){//存在可交易单
                if(level->order_list.front()->quantity > order.quantity){
                    Quantity q = order.quantity;
                    level->order_list.front()->quantity -= order.quantity;
                    order.quantity = 0;
                    #ifndef IGNORE_COUT
                    print_trade(order,*level->order_list.front(),q);
                    #endif
                }else if(level->order_list.front()->quantity == order.quantity){
                    //特别判断：如果剩余是0则需要删除order甚至整个price level
                    Quantity q = order.quantity;
                    level->order_list.front()->quantity = 0;
                    order.quantity = 0;
                    #ifndef IGNORE_COUT
                    print_trade(order,*level->order_list.front(),q);
                    #endif
                    //删除已经空的order
                    level->order_list.erase(level->order_list.begin());
                    //删掉level里面这个list
                    if(level->order_list.empty()){ 
                        Ask.price_level.erase(Ask.price_level.begin());
                    }
                }else{ // 如果order的数量大于订单簿中的，那就需要删掉一整个订单簿中的order，并且寻找下一个
                    //这个时候 order里面的数量更多
                    Quantity q = level->order_list.front()->quantity;
                    order.quantity -= level->order_list.front()->quantity;
                    level->order_list.front()->quantity = 0;
                    //此时需要处理掉这个已经被吃完的tradable单的vector
                    #ifndef IGNORE_COUT
                    print_trade(order,*level->order_list.front(),q);
                    #endif
                    level->order_list.erase(level->order_list.begin());
                    //删掉level里面这个list
                    if(level->order_list.empty()){ // 如果这个pricelevel已经空了，则需要释放
                        // 还要释放掉这个level
                        Ask.price_level.erase(Ask.price_level.begin());
                    }
                }

            }else{
                //这里的情况是：find_tradable_level返回nullptr表示找不到，
                //但是同时order还剩余数量，因此此时应该把剩余的order加到订单簿里面
                //因为当前是GTC good till cancel，所以可以直接保存order，以后IOC的话可能需要注意，要先mock一下是不是够的，不够就过
                if(order.type==TYPE::IOC){
                    #ifndef IGNORE_COUT
                    std::cout<<"[order type]: IOC"<<std::endl<<"cancel the rest:"<<order.quantity<<" shares"<<std::endl;
                    #endif
                    break;
                }else if(order.type==TYPE::GTC){
                    #ifndef IGNORE_COUT
                    std::cout<<"[order type]: GTC"<<std::endl<<"insert the rest:"<<order.quantity<<" shares to the book"<<std::endl;
                    #endif
                    // 把这单插入到订单簿中
                    _add(order,Bid);//此时order方向是bid，添加到bid订单簿里面
                    break;
                }else{
                    #ifndef IGNORE_COUT
                    std::cerr<<"FOK should be judged before this line";
                    #endif
                }
                
                break;
            }

        }
    }else{
        #ifndef IGNORE_COUT
        std::cerr<<"order not valid"<<std::endl;
        #endif
        std::exit(EXIT_FAILURE);
    }
}