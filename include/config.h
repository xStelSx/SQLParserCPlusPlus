#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <unordered_map>
#include <memory>

class Config {
private:
    std::unordered_map<std::string, std::string> settings;
    std::string config_file;

    void load_defaults();
    void parse_line(const std::string& line);

public:
    //Config(const std::string& filename = "database.conf");

    // Получение значений
    size_t get_page_size() const;
    size_t get_max_table_name() const;
    std::string get_data_directory() const;
    size_t get_buffer_pool_size() const;
    bool get_use_wal() const; // Write-Ahead Logging

    // Динамическое изменение
    void set_page_size(size_t size);
    void set_max_table_name(size_t size);
    void save() const;

    // Утилиты
    static Config& instance();
};

// Глобальные константы теперь получаются из конфига
//extern size_t PAGE_SIZE;
//extern size_t MAX_TABLE_NAME;
extern size_t BUFFER_POOL_SIZE;
extern std::string DATA_DIRECTORY;

void init_config(const std::string& config_file = "");

#endif // CONFIG_H