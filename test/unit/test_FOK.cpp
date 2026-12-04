#ifndef CASE_DIR_UNIT
#error "CASE_DIR_UNIT not defined, please configure via CMake"
#endif // 利用CMake里面定义的宏
#include "loader.h" //这里面就包括了struct.h
#include<iostream>
#include<filesystem>
#include "matcher.h"
#include "submit.h"
namespace fs = std::filesystem;

int main(){
    ORDER_BOOK Ask,Bid;
    fs::path path = fs::path(CASE_DIR_UNIT)/ "test_FOK.csv";
    //测试ask单主动去打bid

    load(path,Bid,DIRECTION::Bid);
    load(path,Ask,DIRECTION::Ask);
    std::cout<<std::string(15,'-')<<"Bid Map"<<std::string(15,'-')<<std::endl;
    print_book(Bid);
    std::cout<<std::string(15,'-')<<"Ask Map"<<std::string(15,'-')<<std::endl;
    print_book(Ask);
    ORDER new_ask;
    new_ask.type=TYPE::FOK;
    new_ask.order_id="12";
    new_ask.direction=DIRECTION::Ask;
    new_ask.price=Price(10001);
    new_ask.quantity = Quantity(1000);
    submit(new_ask,Ask,Bid);
    std::cout<<std::endl;
    std::cout<<"after submit"<<std::endl<<std::endl;

    print_book(Bid);
    std::cout<<std::endl;
    std::cout<<"check the following result:"<<std::endl;
    std::cout<<std::string(15,'-')<<"Ask Map"<<std::string(15,'-')<<std::endl;
    print_book(Ask);

    std::cout<<std::string(15,'#')<<"Test2"<<std::string(15,'#')<<std::endl;
    new_ask.type=TYPE::FOK;
    new_ask.order_id="15";
    new_ask.direction=DIRECTION::Ask;
    new_ask.price=Price(10001);
    new_ask.quantity = Quantity(10);
    submit(new_ask,Ask,Bid);
    std::cout<<std::endl;
    std::cout<<"after submit"<<std::endl<<std::endl;

    print_book(Bid);
    std::cout<<std::endl;
    std::cout<<"check the following result:"<<std::endl;
    std::cout<<std::string(15,'-')<<"Ask Map"<<std::string(15,'-')<<std::endl;
    print_book(Ask);

    return 0;

   


}