#pragma once

#include <iostream>

#ifndef ENABLE_COUT
    #define ENABLE_COUT 1
#endif

#if ENABLE_COUT
    #define MYCOUT std::cout
#else
    #define MYCOUT if (true) {} else std::cout
#endif