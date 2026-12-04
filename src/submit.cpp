#include "submit.h"
#include "utils.h"
PRICE_LEVEL* find_tradable_level(const ORDER& order,ORDER_BOOK& book){
    if(order.direction ==DIRECTION::Ask){
        //进来的是卖单，要找高价买单
        //判定一下传进来的book对不对,对于ask单一定要返回bid订单簿里面的order
        if(book.direction!=DIRECTION::Bid){
            std::cerr<<"wrong input book for function: ORDER* find_tradable_order(Price order_price,ORDER_BOOK book, DIRECTION order_direction)"<<std::endl;
            return nullptr;
        } 
        if(book.price_level.empty()) return nullptr;
        Price best_bid = find_best(book);
        if(order.price>best_bid) return nullptr;//没有可以交易的
        return book.price_level.front();

    }
    if(order.direction ==DIRECTION::Bid){
        //进来的是买单，要找低价卖单
        if(book.direction!=DIRECTION::Ask){
            std::cerr<<"wrong input book for function: ORDER* find_tradable_order(Price order_price,ORDER_BOOK book, DIRECTION order_direction)"<<std::endl;
            return nullptr;
        } 
        if(book.price_level.empty()) return nullptr;
        Price best_ask = find_best(book);
        if(order.price<best_ask) return nullptr;//没有可以交易的
        return book.price_level.front();

    }
    return nullptr;
}
void submit(ORDER order,ORDER_BOOK& Ask,ORDER_BOOK& Bid){
    if(order.direction==DIRECTION::Ask){
        // 进来卖单，要check买的簿Bid
        Price order_price = order.price;
        // 单开一个对于FOK的提前判断
        // 编写一个函数，能够立即计算当前订单余量是否足够这个order，如果够就继续，啥也不用管了，不够就kill
        if(order.type==TYPE::FOK){
            bool fok_ok =  _calculate_and_judge_tradable_quantity(order,Bid);
            if(fok_ok){
                std::cout<<"[FOK check] OK"<<std::endl;
            }else{
                std::cout<<"[FOK check] Not enough tradable orders"<<std::endl;
                std::cout<<"abort matching order_id:"<<order.order_id<<std::endl;
                return;
            }
        }
        while(order.quantity>0){
            PRICE_LEVEL* level = find_tradable_level(order,Bid);
            if(level!=nullptr){
                // 如果这单对手刚好够，就可以结束了
                if(level->order_list.front()->quantity >= order.quantity){
                    Quantity q = order.quantity;
                    level->order_list.front()->quantity -= order.quantity;
                    order.quantity = 0;
                    print_trade(order,*level->order_list.front(),q)
                }else{ // 如果order的数量大于订单簿中的，那就需要删掉一整个订单簿中的order，并且寻找下一个
                    //这个时候 order里面的数量更多
                    Quantity q = level->order_list.front()->quantity;
                    order.quantity -= level->order_list.front()->quantity;
                    level->order_list.front()->quantity = 0;
                    //此时需要处理掉这个已经被吃完的tradable单的vector
                    print_trade(order,*level->order_list.front(),q)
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
                    std::cout<<"[order type]: IOC"<<std::endl<<"cancel the rest:"<<order.quantity<<" shares"<<std::endl;
                    break;
                }else if(order.type==TYPE::GTC){
                    std::cout<<"[order type]: GTC"<<std::endl<<"insert the rest:"<<order.quantity<<" shares to the book"<<std::endl;
                    // 把这单插入到订单簿中
                    _add(order,Ask);//此时order方向是ask，添加到ask订单簿里面
                    break;
                }else{
                    std::cerr<<"FOK should be judged before this line";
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
                std::cout<<"[FOK check] OK"<<std::endl;
            }else{
                std::cout<<"[FOK check] Not enough tradable orders"<<std::endl;
                std::cout<<"abort matching order_id:"<<order.order_id<<std::endl;
                return;
            }
        }


        PRICE_LEVEL* level = find_tradable_level(order,Ask);
        if(level==nullptr) return;
        // 当可交易单的数量大于order
        if(level->order_list.front()->quantity >= order.quantity){
            Quantity q = order.quantity;
            level->order_list.front()->quantity -= order.quantity;
            order.quantity = Quantity(0);
            std::cout<<"[order traded]:"<<std::endl;
            std::cout<<"buy order:"<<order.order_id<<std::endl;
            std::cout<<"sell order:"<<level->order_list.front()->order_id<<std::endl;
            std::cout<<"traded price:"<<level->order_list.front()->price<<std::endl;
            std::cout<<"traded quantity:"<<q<<std::endl;
        }else{// 当可交易单的数量不够这个order
            // 说明这单ask会吃掉多个bid的order，甚至整个level
            while(order.quantity>0){
                PRICE_LEVEL* level = find_tradable_level(order,Ask);
                if(level!=nullptr){
                    // 如果这单对手刚好够，就可以结束了
                    if(level->order_list.front()->quantity >= order.quantity){
                        Quantity q = order.quantity;
                        level->order_list.front()->quantity -= order.quantity;
                        order.quantity = 0;
                        std::cout<<"[big order traded]:"<<std::endl;
                        std::cout<<"buy order:"<<order.order_id<<std::endl;
                        std::cout<<"sell order:"<<level->order_list.front()->order_id<<std::endl;
                        std::cout<<"traded price:"<<level->order_list.front()->price<<std::endl;
                        std::cout<<"traded quantity:"<<q<<std::endl;
                    }else{ // 如果order的数量大于订单簿中的，那就需要删掉一整个订单簿中的order，并且寻找下一个
                        //这个时候 order里面的数量更多
                        Quantity q = level->order_list.front()->quantity;
                        order.quantity -= level->order_list.front()->quantity;
                        level->order_list.front()->quantity = 0;
                        //此时需要处理掉这个已经被吃完的tradable单的vector
                        std::cout<<"[big order traded]:"<<std::endl;
                        std::cout<<"buy order:"<<order.order_id<<std::endl;
                        std::cout<<"sell order:"<<level->order_list.front()->order_id<<std::endl;
                        std::cout<<"traded price:"<<level->order_list.front()->price<<std::endl;
                        std::cout<<"traded quantity:"<<q<<std::endl;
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
                        std::cout<<"[order type]: IOC"<<std::endl<<"cancel the rest:"<<order.quantity<<" shares"<<std::endl;
                        break;
                    }else if(order.type==TYPE::GTC){
                        std::cout<<"[order type]: GTC"<<std::endl<<"insert the rest:"<<order.quantity<<" shares to the book"<<std::endl;
                        // 把这单插入到订单簿中
                        _add(order,Ask);//此时order方向是ask，添加到ask订单簿里面
                        break;
                    }else{
                        std::cerr<<"FOK should be judged before this line";
                    }
                    
                    break;
                }

            }
            std::cout<<"done!"<<std::endl;

        }

    }else{
        std::cerr<<"order not valid"<<std::endl;
        std::exit(EXIT_FAILURE);
    }
}