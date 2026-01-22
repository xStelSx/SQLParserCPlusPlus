#include "row.h"
#include <stdexcept>
#include <cstring>
#include <algorithm>

RowHeader::RowHeader() : is_available(true), row_size(0) {}
RowHeader::RowHeader(bool available, uint32_t size) : is_available(available), row_size(size) {}

Row::Row(const Schema* s) : schema(s) {
    data.resize(schema->get_row_size(), 0);
}

// Установка значений
void Row::set_int(const std::string& column_name, int32_t value) {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::INTEGER) {
        throw std::runtime_error("INTEGER column not found: " + column_name);
    }
    char* ptr = data.data() + col->offset;
    memcpy(ptr, &value, sizeof(int32_t));
}

void Row::set_bool(const std::string& column_name, bool value) {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::BOOLEAN) {
        throw std::runtime_error("BOOLEAN column not found: " + column_name);
    }
    char* ptr = data.data() + col->offset;
    memcpy(ptr, &value, sizeof(bool));
}

void Row::set_double(const std::string& column_name, double value) {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::DOUBLE) {
        throw std::runtime_error("DOUBLE column not found: " + column_name);
    }
    char* ptr = data.data() + col->offset;
    memcpy(ptr, &value, sizeof(double));
}

void Row::set_string(const std::string& column_name, const std::string& value) {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::VARCHAR) {
        throw std::runtime_error("VARCHAR column not found: " + column_name);
    }
    char* ptr = data.data() + col->offset;
    size_t len = std::min(value.size(), static_cast<size_t>(col->size - 1));
    memcpy(ptr, value.c_str(), len);
    ptr[len] = '\0';
}

// Получение значений
int32_t Row::get_int(const std::string& column_name) const {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::INTEGER) {
        throw std::runtime_error("INTEGER column not found: " + column_name);
    }
    const char* ptr = data.data() + col->offset;
    int32_t value;
    memcpy(&value, ptr, sizeof(int32_t));
    return value;
}

bool Row::get_bool(const std::string& column_name) const {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::BOOLEAN) {
        throw std::runtime_error("BOOLEAN column not found: " + column_name);
    }
    const char* ptr = data.data() + col->offset;
    bool value;
    memcpy(&value, ptr, sizeof(bool));
    return value;
}

double Row::get_double(const std::string& column_name) const {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::DOUBLE) {
        throw std::runtime_error("DOUBLE column not found: " + column_name);
    }
    const char* ptr = data.data() + col->offset;
    double value;
    memcpy(&value, ptr, sizeof(double));
    return value;
}

std::string Row::get_string(const std::string& column_name) const {
    const Column* col = schema->get_column(column_name);
    if (!col || col->type != DataType::VARCHAR) {
        throw std::runtime_error("VARCHAR column not found: " + column_name);
    }
    const char* ptr = data.data() + col->offset;
    return std::string(ptr);
}

// Управление состоянием
bool Row::is_available() const {
    return header.is_available;
}

void Row::mark_deleted() {
    header.is_available = false;
}

void Row::mark_available() {
    header.is_available = true;
}

// Доступ к данным
const std::vector<char>& Row::get_data() const {
    return data;
}

std::vector<char>& Row::get_data() {
    return data;
}

uint32_t Row::get_total_size() const {
    return sizeof(RowHeader) + static_cast<uint32_t>(data.size());
}