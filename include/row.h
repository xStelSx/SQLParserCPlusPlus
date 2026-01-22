#ifndef ROW_H
#define ROW_H

#include "schema.h"
#include <vector>
#include <string>

// ========== СТРУКТУРА ЗАГОЛОВКА СТРОКИ ==========
#pragma pack(push, 1) // сохраняем текущую упаковку и выравниваем по 1 байту
struct RowHeader {
    bool is_available;
    uint32_t row_size;

    RowHeader();
    RowHeader(bool available, uint32_t size);
};
#pragma pack(pop) //восстанавливаем предыдущую упаковку

// ========== КЛАСС СТРОКИ ==========
class Row {
private:
    std::vector<char> data;
    const Schema* schema;
    RowHeader header;

public:
    Row(const Schema* s);

    // Установка значений
    void set_int(const std::string& column_name, int32_t value);
    void set_bool(const std::string& column_name, bool value);
    void set_double(const std::string& column_name, double value);
    void set_string(const std::string& column_name, const std::string& value);

    // Получение значений
    int32_t get_int(const std::string& column_name) const;
    bool get_bool(const std::string& column_name) const;
    double get_double(const std::string& column_name) const;
    std::string get_string(const std::string& column_name) const;

    // Управление состоянием
    bool is_available() const;
    void mark_deleted();
    void mark_available();

    // Доступ к данным
    const std::vector<char>& get_data() const;
    std::vector<char>& get_data();
    uint32_t get_total_size() const;

    // Получение схемы (ДОБАВЛЕНО)
    const Schema* get_schema() const { return schema; }
};

#endif // ROW_H