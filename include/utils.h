#pragma once
#include "struct.h"
#include<iostream>
#include<string>
#include <cassert>
#include<cstdlib>
/**
 * 统一格式打印order book的函数
 */
void print_book(ORDER_BOOK book);
bool cmp_decending(PRICE_LEVEL* a, PRICE_LEVEL* b);
bool cmp_ascending(PRICE_LEVEL* a, PRICE_LEVEL* b);
Price find_best(ORDER_BOOK& book);
/**
 * 在submit中用于统计FOK的order对手数量是否足够，若不足提前熔断
 */
bool _calculate_and_judge_tradable_quantity(ORDER order,ORDER_BOOK& book);
void print_trade(ORDER pos_side, ORDER neg_side, Quantity q);