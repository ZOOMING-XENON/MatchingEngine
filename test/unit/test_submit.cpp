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
    fs::path path = fs::path(CASE_DIR_UNIT)/ "test_submit.csv";
    //测试ask单主动去打bid

    //情况1：只打掉1单
    load(path,Bid,DIRECTION::Bid);
    print_book(Bid);
    print_book(Ask);
    ORDER new_ask,new_bid;
    new_ask.order_id="12";
    new_ask.direction=DIRECTION::Ask;
    new_ask.price=Price(9900);//卖99.00 10股
    new_ask.quantity = Quantity(10);
    submit(new_ask,Ask,Bid);
    std::cout<<std::endl;
    std::cout<<"after submit"<<std::endl<<std::endl;
    print_book(Bid);
    print_book(Ask);
    std::cout<<std::endl;


    //情况2：连续扫空
    new_ask.order_id="13";
    new_ask.direction=DIRECTION::Ask;
    new_ask.price=Price(9900);//卖99.00 190股
    new_ask.quantity = Quantity(190);
    submit(new_ask,Ask,Bid);
    std::cout<<std::endl;
    std::cout<<"after submit"<<std::endl;
    std::cout<<std::endl;
    std::cout<<"[check] now it should be empty for both book"<<std::endl;
    print_book(Bid);
    print_book(Ask);

     
    //1买99.00 200股
    new_ask.order_id="14";
    new_ask.direction=DIRECTION::Bid;
    new_ask.price=Price(9900);
    new_ask.quantity = Quantity(200);
    new_ask.type = TYPE::GTC;
    submit(new_ask,Ask,Bid);
    std::cout<<"[check] step 1"<<std::endl;
    print_book(Bid);
    print_book(Ask);

    //2买99.00 200股
    new_ask.order_id="15";
    new_ask.direction=DIRECTION::Bid;
    new_ask.price=Price(9900);
    new_ask.quantity = Quantity(200);
    new_ask.type = TYPE::GTC;
    submit(new_ask,Ask,Bid);
    std::cout<<"[check] step 2"<<std::endl;
    print_book(Bid);
    print_book(Ask);

    //3买99.00 200股
    new_ask.order_id="16";
    new_ask.direction=DIRECTION::Bid;
    new_ask.price=Price(9900);
    new_ask.quantity = Quantity(200);
    new_ask.type = TYPE::GTC;
    submit(new_ask,Ask,Bid);
    std::cout<<"step3"<<std::endl;
    print_book(Ask);
    print_book(Bid);
    std::cout<<"[check] step 3"<<std::endl;
    print_book(Bid);
    print_book(Ask);
   
    //4卖99.01 100股
    new_ask.order_id="21";
    new_ask.direction=DIRECTION::Ask;
    new_ask.price=Price(9901);
    new_ask.quantity = Quantity(100);
    submit(new_ask,Ask,Bid);
    std::cout<<"[check] step 4 should not be able to sell but should be in the Ask book"<<std::endl;
    print_book(Ask);
    print_book(Bid);

    //5卖98.99 500股FOK
    new_ask.order_id="21";
    new_ask.direction=DIRECTION::Ask;
    new_ask.type=TYPE::FOK;
    new_ask.price=Price(9899);
    new_ask.quantity = Quantity(500);//应该卖出后，ask还剩100股
    submit(new_ask,Ask,Bid);
    std::cout<<"[check] step 5 Bid should remain 100 shares"<<std::endl;
    print_book(Ask);
    print_book(Bid);

    //6卖98.99 500股FOK
    new_ask.order_id="21";
    new_ask.direction=DIRECTION::Ask;
    new_ask.type=TYPE::FOK;
    new_ask.price=Price(9899);
    new_ask.quantity = Quantity(500);//应该卖不出
    submit(new_ask,Ask,Bid);
    std::cout<<"[check] step 6 this FOK should be unable to sell "<<std::endl;
    print_book(Ask);
    print_book(Bid);

    //6卖98.99 500股GTC
    new_ask.order_id="21";
    new_ask.direction=DIRECTION::Ask;
    new_ask.type=TYPE::GTC;
    new_ask.price=Price(9899);
    new_ask.quantity = Quantity(500);//应该卖出后剩余，卖单新增400股
    submit(new_ask,Ask,Bid);
    std::cout<<"[check] step 7 this GTC should remain new 400 shares to the Ask Book "<<std::endl;
    print_book(Ask);
    print_book(Bid);
}