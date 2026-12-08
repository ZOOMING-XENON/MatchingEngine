#include<iostream>
#include<benchmark/benchmark.h>
#include"workloads.h"
#include"submit.h"
#include"utils.h"

int level_scale = 20;
int order_scale = 100;

static void BM_SubmitBatch(benchmark::State& state){
    std::mt19937 rng{SEED};//随机数生成器
    
    std::vector<ORDER> ask_serie = make_ask_orders(level_scale,order_scale,rng);//使用同一个随机数生成器，保证不会seed相同ask、bid数据完全吻合
    std::vector<ORDER> bid_serie = make_bid_orders(level_scale,order_scale,rng);
    if(ask_serie.size()!=bid_serie.size()){
        state.SkipWithError("order counts differ");
        return ;
    }

    ORDER_BOOK ask{DIRECTION::Ask, {}};
    ORDER_BOOK bid{DIRECTION::Bid, {}};

    for (auto _ : state) {
        state.PauseTiming();
        ask = ORDER_BOOK{DIRECTION::Ask, {}};
        bid = ORDER_BOOK{DIRECTION::Bid, {}};
        state.ResumeTiming();

        
        // 把原来的提交循环移到这里，交替 submit 一笔 ask 和一笔 bid。
        for(int i = 0 ; i < ask_serie.size() ; i++){
            submit(ask_serie[i],ask,bid);
            submit(bid_serie[i],ask,bid);
        }
    }

}
BENCHMARK(BM_SubmitBatch)->Unit(benchmark::kMicrosecond)->UseRealTime();



// int main(){
//     std::mt19937 rng{SEED};//随机数生成器
//     ORDER_BOOK ASK{DIRECTION::Ask, {}};
//     ORDER_BOOK BID{DIRECTION::Bid, {}};
//     std::vector<ORDER> ask_serie = make_ask_orders(level_scale,order_scale,rng);//使用同一个随机数生成器，保证不会seed相同ask、bid数据完全吻合
//     std::vector<ORDER> bid_serie = make_bid_orders(level_scale,order_scale,rng);
//     if(ask_serie.size()!=bid_serie.size()){
//         std::cout<<"for testing, ask_serie's size must equal bid_serie's"<<std::endl;
//         return 1;
//     }
//     print_data(ask_serie);
//     std::cout<<std::endl;
//     print_data(bid_serie);
//     for(int i = 0 ; i < ask_serie.size() ; i++){
//         submit(ask_serie[i],ASK,BID);
//         submit(bid_serie[i],ASK,BID);
//     }
//     print_book(ASK);
//     print_book(BID);
//     std::cout<<"[complete tasks!] random seed: "<<SEED<<std::endl;
//     std::cout<<"[test scale]: "<<level_scale<<" levels ; "<<order_scale<<" orders per level"<<std::endl;
    




//     return 0;
// }