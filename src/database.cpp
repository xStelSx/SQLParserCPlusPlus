#include "database.h"
#include <stdexcept>
#include <iostream>

Database::Database(const std::string& path, bool create_new) : file_path(path) {
    file_manager = std::make_shared<FileManager>(path, create_new);
}

std::shared_ptr<Table> Database::create_table(const std::string& name, const Schema& schema) {
    if (tables.find(name) != tables.end()) {
        throw std::runtime_error("Table already exists: " + name);
    }

    auto table = std::make_shared<Table>(name, schema, file_manager);
    tables[name] = table;
    return table;
}

std::shared_ptr<Table> Database::get_table(const std::string& name) {
    auto it = tables.find(name);
    if (it != tables.end()) {
        return it->second;
    }
    return nullptr;
}

size_t Database::get_file_size() const {
    return file_manager->get_file_size();
}

bool Database::drop_table(const std::string& name) {
    std::cout << "[DB] Dropping table: " << name << std::endl;

    auto it = tables.find(name);
    if (it == tables.end()) {
        std::cout << "[DB] Table not found: " << name << std::endl;
        return false;
    }


    tables.erase(it);

    std::cout << "[DB] Table removed from memory: " << name << std::endl;


    return true;
}