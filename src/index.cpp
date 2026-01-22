#include "index.h"
#include <algorithm>

Index::Index(const std::string& col_name, DataType type)
    : column_name(col_name), column_type(type) {
}

void Index::add_entry(int32_t value, uint64_t position) {
    int_index[value].push_back(position);
}

void Index::add_entry(const std::string& value, uint64_t position) {
    string_index[value].push_back(position);
}

std::vector<uint64_t> Index::find(int32_t value) const {
    auto it = int_index.find(value);
    if (it != int_index.end()) {
        return it->second;
    }
    return {};
}

std::vector<uint64_t> Index::find(const std::string& value) const {
    auto it = string_index.find(value);
    if (it != string_index.end()) {
        return it->second;
    }
    return {};
}

void Index::remove_entry(int32_t value, uint64_t position) {
    auto it = int_index.find(value);
    if (it != int_index.end()) {
        auto& positions = it->second;
        positions.erase(std::remove(positions.begin(), positions.end(), position),
            positions.end());
        if (positions.empty()) {
            int_index.erase(it);
        }
    }
}

void Index::remove_entry(const std::string& value, uint64_t position) {
    auto it = string_index.find(value);
    if (it != string_index.end()) {
        auto& positions = it->second;
        positions.erase(std::remove(positions.begin(), positions.end(), position),
            positions.end());
        if (positions.empty()) {
            string_index.erase(it);
        }
    }
}

size_t Index::size() const {
    if (column_type == DataType::INTEGER || column_type == DataType::BOOLEAN) {
        return int_index.size();
    }
    else if (column_type == DataType::VARCHAR) {
        return string_index.size();
    }
    return 0;
}