#ifndef DATABASE_H
#define DATABASE_H

#include "table.h"
#include <string>
#include <memory>
#include <unordered_map>

// ========== КЛАСС БАЗЫ ДАННЫХ ==========
class Database {
private:
    std::shared_ptr<FileManager> file_manager;
    std::string file_path;
    std::unordered_map<std::string, std::shared_ptr<Table>> tables;

public:
    Database(const std::string& path, bool create_new = true);

    // Управление таблицами
    std::shared_ptr<Table> create_table(const std::string& name, const Schema& schema);
    std::shared_ptr<Table> get_table(const std::string& name);
    bool drop_table(const std::string& name);

    // Информация о базе данных
    size_t get_file_size() const;
};

#endif // DATABASE_H