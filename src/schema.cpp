#include "schema.h"
#include <stdexcept>

Schema::Schema() : row_size(0) {}

void Schema::add_column(const std::string& name, DataType type) {
    if (has_column(name)) {
        throw std::runtime_error("Column already exists: " + name);
    }

    uint32_t size = 0;
    switch (type) {
    case DataType::INTEGER: size = sizeof(int32_t); break;
    case DataType::BOOLEAN: size = sizeof(bool); break;
    case DataType::DOUBLE: size = sizeof(double); break;
    case DataType::VARCHAR:
        throw std::runtime_error("add_column_varchar varchar");
    }

    Column col(name, type, size);
    col.offset = row_size;
    columns.push_back(col);
    column_index[name] = columns.size() - 1;
    row_size += size;
}

void Schema::add_column_varchar(const std::string& name, uint32_t max_length) {
    if (has_column(name)) {
        throw std::runtime_error("Column already exists: " + name);
    }

    Column col(name, DataType::VARCHAR, max_length);
    col.offset = row_size;
    columns.push_back(col);
    column_index[name] = columns.size() - 1;
    row_size += max_length;
}

const Column* Schema::get_column(const std::string& name) const {
    auto it = column_index.find(name);
    if (it != column_index.end()) {
        return &columns[it->second];
    }
    return nullptr;
}

size_t Schema::get_column_count() const {
    return columns.size();
}

uint32_t Schema::get_row_size() const {
    return row_size;
}

bool Schema::has_column(const std::string& name) const {
    return column_index.find(name) != column_index.end();
}