# include "workloads.h"

//对于bench的全局变量


const Price base_price = static_cast<Price>(10000);
std::vector<ORDER> make_ask_orders(int levels,int orders,std::mt19937& rng){
    std::uniform_int_distribution<Price> price_offset{-50, 50};
    std::uniform_int_distribution<Quantity> quantity{1, 1000};
    std::vector<ORDER> gen;
    for(int i = 0 ; i < levels ; i++){ // 生成例如100，101, 102等价格
        Price level_price = base_price + price_offset(rng);
        for(int j = 0 ; j < orders ; j++){
            const Quantity order_quantity = quantity(rng);
            gen.push_back(ORDER{"ask-"+std::to_string(i)+"-"+std::to_string(j),
                                TYPE::GTC,
                                level_price,
                                order_quantity,
                                DIRECTION::Ask });
        }
    }
    return gen;
}

std::vector<ORDER> make_bid_orders(int levels,int orders,std::mt19937& rng){
    std::uniform_int_distribution<Price> price_offset{-50, 50};
    std::uniform_int_distribution<Quantity> quantity{1, 1000};
    std::vector<ORDER> gen;
    std::srand(SEED);
    for(int i = 0 ; i < levels ; i++){ 
        Price level_price = base_price + price_offset(rng);
        for(int j = 0 ; j < orders ; j++){
            const Quantity order_quantity = quantity(rng);
            gen.push_back(ORDER{"bid-"+std::to_string(i)+"-"+std::to_string(j),
                                TYPE::GTC,
                                level_price,
                                order_quantity,
                                DIRECTION::Bid });
        }
    }
    return gen;
}

std::vector<ORDER> make_general_orders(int levels,int orders,DIRECTION direction,TYPE type,std::string base_name, std::mt19937& rng){
    std::uniform_int_distribution<Price> price_offset{-50, 50};
    std::uniform_int_distribution<Quantity> quantity{1, 1000};
    std::vector<ORDER> gen;
    std::srand(SEED);
    for(int i = 0 ; i < levels ; i++){ 
        Price level_price = base_price + price_offset(rng);
        for(int j = 0 ; j < orders ; j++){
            const Quantity order_quantity = quantity(rng);
            gen.push_back(ORDER{base_name+"-"+std::to_string(i)+"-"+std::to_string(j),
                                type,
                                level_price,
                                order_quantity,
                                direction });
        }
    }
    return gen;
}


void print_data(std::vector<ORDER> orders){
    std::cout<<std::string(10,'-')<<"orders"<<std::string(10,'-')<<std::endl;
    for(auto o : orders){
        std::string type = o.type==TYPE::FOK?"FOK":o.type==TYPE::GTC?"GTC":"IOC";
        std::string direction = o.direction == DIRECTION::Ask?"Ask":"Bid";
        std::cout<<o.order_id<<" "<<type<<" "<<o.price<<" "<<o.quantity<<std::endl;
    }
}