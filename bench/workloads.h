#pragma once
#include<cstdint>
#define Small_Level 1
#define Midium_Level 2
#define Large_Level 3
#include<vector>
#include<iostream>
#include "struct.h"
#include<cstdlib>
#include <random>
#define SEED 10
std::vector<ORDER> make_ask_orders(int levels, int orders,std::mt19937& rng);
std::vector<ORDER> make_bid_orders(int levels,int orders,std::mt19937& rng);
std::vector<ORDER> make_general_orders(int levels,int orders,DIRECTION direction,TYPE type,std::string base_name, std::mt19937& rng);
void print_data(std::vector<ORDER> orders);