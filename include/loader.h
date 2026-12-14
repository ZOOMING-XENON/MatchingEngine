#pragma once

#include "struct.h"

#include <filesystem>
#include <vector>

// Parse four-column CSV orders in file order. Prices are returned in ticks.
std::vector<ORDER> read_orders(const std::filesystem::path& file_path);
