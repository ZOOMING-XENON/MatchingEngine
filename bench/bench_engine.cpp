#include<iostream>
#include"workloads.h"
#include"submit.h"
#include"utils.h"

int main(){
    std::mt19937 rng{SEED};//随机数生成器
    ORDER_BOOK ASK{DIRECTION::Ask, {}};
    ORDER_BOOK BID{DIRECTION::Bid, {}};
    std::vector<ORDER> ask_serie = make_ask_orders(10,10,rng);//使用同一个随机数生成器，保证不会seed相同ask、bid数据完全吻合
    std::vector<ORDER> bid_serie = make_bid_orders(10,10,rng);
    if(ask_serie.size()!=bid_serie.size()){
        std::cout<<"for testing, ask_serie's size must equal bid_serie's"<<std::endl;
        return 1;
    }
    print_data(ask_serie);
    std::cout<<std::endl;
    print_data(bid_serie);
    for(int i = 0 ; i < ask_serie.size() ; i++){
        submit(ask_serie[i],ASK,BID);
        submit(bid_serie[i],ASK,BID);
    }
    print_book(ASK);
    print_book(BID);
    std::cout<<"[complete tasks!] random seed: "<<SEED<<std::endl;
    




    return 0;
}