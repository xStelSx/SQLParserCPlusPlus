#include "config.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <iostream>

// Инициализация глобальных переменных
size_t PAGE_SIZE = 4096;
size_t MAX_TABLE_NAME = 32;
size_t BUFFER_POOL_SIZE = 100;
std::string DATA_DIRECTORY = "./data";

Config::Config(const std::string& filename) : config_file(filename) {
    load_defaults();

    if (!filename.empty()) {
        std::ifstream file(filename);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                parse_line(line);
            }
            file.close();
        }
        else {
            std::cerr << "Warning: Config file '" << filename << "' not found, using defaults" << std::endl;
        }
    }

    // Обновляем глобальные переменные
    PAGE_SIZE = get_page_size();
    MAX_TABLE_NAME = get_max_table_name();
    BUFFER_POOL_SIZE = get_buffer_pool_size();
    DATA_DIRECTORY = get_data_directory();
}

void Config::load_defaults() {
    settings["page_size"] = "4096";
    settings["max_table_name"] = "32";
    settings["data_directory"] = "./data";
    settings["buffer_pool_size"] = "100";
    settings["use_wal"] = "true";
    settings["wal_file"] = "wal.log";
    settings["checkpoint_interval"] = "1000"; // в миллисекундах
}

void Config::parse_line(const std::string& line) {
    std::string trimmed = line;

    // Удаляем пробелы
    trimmed.erase(std::remove_if(trimmed.begin(), trimmed.end(),
        [](unsigned char c) { return std::isspace(c); }),
        trimmed.end());

    // Пропускаем комментарии и пустые строки
    if (trimmed.empty() || trimmed[0] == '#') {
        return;
    }

    size_t pos = trimmed.find('=');
    if (pos != std::string::npos) {
        std::string key = trimmed.substr(0, pos);
        std::string value = trimmed.substr(pos + 1);
        settings[key] = value;
    }
}

size_t Config::get_page_size() const {
    auto it = settings.find("page_size");
    if (it != settings.end()) {
        return std::stoul(it->second);
    }
    return 4096;
}

size_t Config::get_max_table_name() const {
    auto it = settings.find("max_table_name");
    if (it != settings.end()) {
        return std::stoul(it->second);
    }
    return 32;
}

std::string Config::get_data_directory() const {
    auto it = settings.find("data_directory");
    if (it != settings.end()) {
        return it->second;
    }
    return "./data";
}

size_t Config::get_buffer_pool_size() const {
    auto it = settings.find("buffer_pool_size");
    if (it != settings.end()) {
        return std::stoul(it->second);
    }
    return 100;
}

bool Config::get_use_wal() const {
    auto it = settings.find("use_wal");
    if (it != settings.end()) {
        return it->second == "true" || it->second == "1";
    }
    return true;
}

void Config::set_page_size(size_t size) {
    settings["page_size"] = std::to_string(size);
    PAGE_SIZE = size;
}

void Config::set_max_table_name(size_t size) {
    settings["max_table_name"] = std::to_string(size);
    MAX_TABLE_NAME = size;
}

void Config::save() const {
    std::ofstream file(config_file.empty() ? "database.conf" : config_file);
    if (file.is_open()) {
        file << "# Database Configuration File\n\n";
        file << "page_size=" << get_page_size() << "\n";
        file << "max_table_name=" << get_max_table_name() << "\n";
        file << "data_directory=" << get_data_directory() << "\n";
        file << "buffer_pool_size=" << get_buffer_pool_size() << "\n";
        file << "use_wal=" << (get_use_wal() ? "true" : "false") << "\n";
        file << "wal_file=wal.log\n";
        file << "checkpoint_interval=1000\n";
        file.close();
    }
}

Config& Config::instance() {
    static Config instance;
    return instance;
}

void init_config(const std::string& config_file) {
    static Config config(config_file);
}