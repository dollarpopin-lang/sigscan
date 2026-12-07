#pragma once
#include <string>
#include <vector>
#include <cstddef>

std::vector<std::size_t> find_signature(const std::vector<char>& buffer, const std::string& signature);