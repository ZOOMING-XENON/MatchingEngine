#ifndef CASE_DIR_UNIT
#error "CASE_DIR_UNIT not defined, please configure via CMake"
#endif // 利用CMake里面定义的宏
#include "loader.h" //这里面就包括了struct.h
#include<iostream>
#include<filesystem>
#include "submit.h"
namespace fs = std::filesystem;

int main(){
    // 检验fok的逻辑：
    // 挂单A: ask 100.00 3, B: ask 100.00 5
    // 进入新单： bid 101.00 9
    // 检验最后的ask和bid的book，ask是否是两单ask没变，bid是否是没有单了
    ORDER_BOOK Ask{DIRECTION::Ask,{}};
    ORDER_BOOK Bid{DIRECTION::Bid,{}};
    ORDER A{"Ask-1",TYPE::GTC,10000,3,DIRECTION::Ask};
    ORDER B{"Ask-2",TYPE::GTC,10000,5,DIRECTION::Ask};
    ORDER C{"Bid-FOK",TYPE::FOK,10100,9,DIRECTION::Bid};
    submit(A,Ask,Bid);
    submit(B,Ask,Bid);
    submit(C,Ask,Bid);
    // 判定剩余
    if (Ask.price_level.size() != 1) {
        std::cerr << "Expected one ask price level after insufficient FOK, got "
                << Ask.price_level.size() << '\n';
        return 1; //ctest是看如果return为1
    }
    if (Ask.price_level.front()->price!=10000){
        std::cerr<<"Expected Ask price being 10000, got "<<Ask.price_level.front()->price<<std::endl;
        return 1;
    }
    // 判定具体盘口 A
    if (Ask.price_level.front()->order_list.size()!=2){
        std::cerr<<"Ask's size should be 2, got"<<Ask.price_level.front()->order_list.size()<<std::endl;
        return 1;
    }

    if(Ask.price_level.front()->order_list[0]->order_id!="Ask-1"){
        std::cerr << "Expected first ask order being Ask-1, got"
                    << Ask.price_level.front()->order_list[0]->order_id
                    << std::endl;
        return 1;
    }
    if(Ask.price_level.front()->order_list[0]->type!=TYPE::GTC){
        std::cerr << "Expected first ask order being GTC"
                    << std::endl;
        return 1;
    }if(Ask.price_level.front()->order_list[0]->quantity!=3){
        std::cerr << "Expected first ask order quantity is 3, got"
                    << Ask.price_level.front()->order_list[0]->quantity
                    << std::endl;
        return 1;
    }

     // 判定具体盘口 B
    if(Ask.price_level.front()->order_list[1]->order_id!="Ask-2"){
        std::cerr << "Expected first ask order being Ask-2, got"
                    << Ask.price_level.front()->order_list[1]->order_id
                    << std::endl;
        return 1;
    }
    if(Ask.price_level.front()->order_list[1]->type!=TYPE::GTC){
        std::cerr << "Expected first ask order being GTC"
                    << std::endl;
        return 1;
    }if(Ask.price_level.front()->order_list[1]->quantity!=5){
        std::cerr << "Expected first ask order quantity is 5, got"
                    << Ask.price_level.front()->order_list[1]->quantity
                    << std::endl;
        return 1;
    }

    // 判定Bid
    if(!Bid.price_level.empty()){
        std::cerr<<"expected Bid map empty, got not empty"<<std::endl;
        return 1;
    }

    return 0;
}