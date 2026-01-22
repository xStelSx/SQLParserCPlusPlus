#ifndef SCHEMA_H
#define SCHEMA_H

#include <string>
#include <vector>
#include <unordered_map>

// ========== ÒÈÏÛ ÄÀÍÍÛÕ ==========
enum class DataType { INTEGER, BOOLEAN, DOUBLE, VARCHAR };

// ========== ÑÒĞÓÊÒÓĞÀ ÑÒÎËÁÖÀ ==========
struct Column {
    std::string name;
    DataType type;
    uint32_t size;
    uint32_t offset;

    Column(const std::string& n, DataType t, uint32_t s = 0)
        : name(n), type(t), size(s), offset(0) {}
};

// ========== ÊËÀÑÑ ÑÕÅÌÛ ==========
class Schema {
private:
    std::vector<Column> columns;
    std::unordered_map<std::string, size_t> column_index;
    uint32_t row_size;

public:
    Schema();
    void add_column(const std::string& name, DataType type);
    void add_column_varchar(const std::string& name, uint32_t max_length);
    const Column* get_column(const std::string& name) const;
    size_t get_column_count() const;
    uint32_t get_row_size() const;
    bool has_column(const std::string& name) const;

    // Èòåğàòîğû
    auto begin() const { return columns.begin(); }
    auto end() const { return columns.end(); }
};

#endif // SCHEMA_H