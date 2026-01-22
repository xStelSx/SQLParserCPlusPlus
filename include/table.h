#ifndef TABLE_H
#define TABLE_H

#include "schema.h"
#include "row.h"
#include "file_manager.h"
#include "index.h"
#include <memory>
#include <functional>
#include <vector>
#include <unordered_map>

class Table {
private:
    std::string name;
    Schema schema;
    std::shared_ptr<FileManager> file_manager;
    uint32_t first_page;
    uint32_t last_page;

    // Индексы по имени столбца
    std::unordered_map<std::string, std::shared_ptr<Index>> indexes;

    // Карта для O(1) удаления по ID: row_id -> (page_num, offset)
    std::unordered_map<int32_t, std::pair<uint32_t, uint32_t>> row_positions;

public:
    Table(const std::string& n, const Schema& s, std::shared_ptr<FileManager> fm);

    // Основные операции
    void insert(const Row& row);
    std::vector<Row> select(std::function<bool(const Row&)> condition = nullptr) const;
    size_t update(std::function<bool(const Row&)> condition,
        std::function<void(Row&)> updater);
    size_t delete_rows(std::function<bool(const Row&)> condition);

    // Новые операции
    bool create_index(const std::string& column_name);
    bool drop_index(const std::string& column_name);
    std::vector<Row> select_by_index(const std::string& column_name, int32_t value) const;
    std::vector<Row> select_by_index(const std::string& column_name,
        const std::string& value) const;

    // O(1) операции удаления
    bool delete_row_by_id(int32_t id);
    bool delete_row_by_position(uint32_t page_num, uint32_t offset);

    // Вспомогательные методы
    const std::string& get_name() const;
    const Schema& get_schema() const;
    Row create_row() const;
    uint32_t get_row_count() const;

    void rebuild_all_indexes();

private:
    void write_row_to_page(const Row& row, uint32_t page_num, uint32_t position);
    void read_row_from_page(Row& row, uint32_t page_num, uint32_t position) const;
    uint64_t calculate_position(uint32_t page_num, uint32_t offset) const;

    void update_indexes_for_row(const Row& row, uint64_t position, bool is_delete = false);

    // Извлечение ID строки для O(1) операций
    int32_t extract_row_id(const Row& row) const;

    // Методы для работы с позициями строк
    void save_row_position(int32_t row_id, uint32_t page_num, uint32_t offset);
    bool remove_row_position(int32_t row_id);
    std::pair<uint32_t, uint32_t> get_row_position(int32_t row_id) const;

    // Методы для оптимизации производительности
    void compact(); // Компактификация таблицы
    std::vector<std::pair<uint32_t, uint32_t>> get_free_slots() const; // Получение свободных слотов

    // Статистика
    void print_statistics() const;
    size_t get_index_count() const;
    std::vector<std::string> get_indexed_columns() const;
    bool has_index(const std::string& column_name) const;

    // Отладочные методы
    void debug_print_row_positions() const;
};

#endif // TABLE_H