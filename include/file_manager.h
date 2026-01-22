#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include <fstream>

// ========== КОНСТАНТЫ ==========
constexpr size_t PAGE_SIZE = 4096; // 4KB
constexpr size_t MAX_TABLE_NAME = 32;

// ========== СТРУКТУРА ЗАГОЛОВКА СТРАНИЦЫ ==========
#pragma pack(push, 1)
struct PageHeader {
    char table_name[MAX_TABLE_NAME];
    uint32_t page_number;
    uint32_t next_page;
    uint32_t write_ptr;
    uint32_t free_space;
    bool is_available;
    uint8_t padding[3]; //выравнивающие байты

    PageHeader();
};
#pragma pack(pop)

// ========== КЛАСС ФАЙЛОВОГО МЕНЕДЖЕРА ==========
class FileManager {
private:
    std::fstream file;
    std::string file_path;

public:
    FileManager(const std::string& path, bool create_new = false);
    ~FileManager();

    // Основные операции
    size_t get_file_size();
    void read_page(uint32_t page_number, char* buffer);
    void write_page(uint32_t page_number, const char* buffer);

    // Работа с заголовками
    PageHeader read_page_header(uint32_t page_number);
    void write_page_header(uint32_t page_number, const PageHeader& header);

    // Управление страницами
    uint32_t allocate_page(const std::string& table_name = ""); //выделение новой страницы
    void update_next_page(uint32_t page_number, uint32_t next_page); //обновление связи между страницами

private:
    void seek_to_page(uint32_t page_number); //позиционирование в файле
};

#endif // FILE_MANAGER_H