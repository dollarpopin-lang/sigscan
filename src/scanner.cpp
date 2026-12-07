#include "scanner.h"
#include <algorithm>
#include <iterator>

std::vector<std::size_t> find_signature(const std::vector<char>& buffer, const std::string& signature) {
    std::vector<std::size_t> offsets;

    if (buffer.empty() || signature.empty()) return offsets;

    auto it = buffer.begin();

    while ((it = std::search(it, buffer.end(), signature.begin(), signature.end())) != buffer.end()) {
        offsets.push_back(std::distance(buffer.begin(), it));
        it++;
    }

    return offsets;
}