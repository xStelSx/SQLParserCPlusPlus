#ifndef INDEX_H
#define INDEX_H

#include <unordered_map>
#include <vector>
#include <string>
#include <memory>
#include "row.h"

class Index {
private:
    std::unordered_map<int32_t, std::vector<uint64_t>> int_index; // value -> positions
    std::unordered_map<std::string, std::vector<uint64_t>> string_index;
    std::string column_name;
    DataType column_type;

public:
    Index(const std::string& col_name, DataType type);

    void add_entry(int32_t value, uint64_t position);
    void add_entry(const std::string& value, uint64_t position);

    std::vector<uint64_t> find(int32_t value) const;
    std::vector<uint64_t> find(const std::string& value) const;

    void remove_entry(int32_t value, uint64_t position);
    void remove_entry(const std::string& value, uint64_t position);

    const std::string& get_column_name() const { return column_name; }
    DataType get_column_type() const { return column_type; }

    size_t size() const;
};

#endif // INDEX_H