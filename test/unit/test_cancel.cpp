#ifndef CASE_DIR_UNIT
#error "CASE_DIR_UNIT not defined, please configure via CMake"
#endif // 利用CMake里面定义的宏
#include "loader.h" //这里面就包括了struct.h
#include<iostream>
#include<filesystem>
#include "matcher.h"
#include "submit.h"
#include "cancel.h"
namespace fs = std::filesystem;

int main(){
    ORDER_BOOK Ask,Bid;
    fs::path path = fs::path(CASE_DIR_UNIT)/ "test_cancel.csv";
    std::cout<<path<<std::endl;
    load(path,Bid,DIRECTION::Bid);
    load(path,Ask,DIRECTION::Ask);
    print_book(Bid);
    print_book(Ask);
    ORDER o;
    o.order_id = "1";
    o.price = Price(10001);
    o.direction = DIRECTION::Bid;
    _cancel(o,Ask,Bid);

    std::cout<<std::endl;
    std::cout<<"after cancel:"<<std::endl<<std::endl;
    print_book(Bid);
    print_book(Ask);
    std::cout<<std::endl;


}