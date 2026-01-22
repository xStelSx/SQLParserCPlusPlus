#include "file_manager.h"
#include <stdexcept>
#include <cstring>
#include <vector>

PageHeader::PageHeader() {
    memset(this, 0, sizeof(PageHeader));
    free_space = PAGE_SIZE - sizeof(PageHeader);
    is_available = true;
    write_ptr = sizeof(PageHeader);
}

FileManager::FileManager(const std::string& path, bool create_new) : file_path(path) {
    if (create_new) {
        file.open(path, std::ios::binary | std::ios::out | std::ios::trunc);
        if (!file.is_open()) throw std::runtime_error("Cannot create file: " + path);
        file.close();
    }

    file.open(path, std::ios::binary | std::ios::in | std::ios::out);
    if (!file.is_open()) throw std::runtime_error("Cannot open file: " + path);
}

FileManager::~FileManager() {
    if (file.is_open()) file.close();
}

size_t FileManager::get_file_size() {
    file.seekg(0, std::ios::end);
    size_t size = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);
    return size;
}

void FileManager::read_page(uint32_t page_number, char* buffer) {
    seek_to_page(page_number);
    file.read(buffer, PAGE_SIZE);
    if (!file) {
        throw std::runtime_error("Failed to read page " + std::to_string(page_number));
    }
}

void FileManager::write_page(uint32_t page_number, const char* buffer) {
    seek_to_page(page_number);
    file.write(buffer, PAGE_SIZE);
    if (!file) {
        throw std::runtime_error("Failed to write page " + std::to_string(page_number));
    }
    file.flush();
}

PageHeader FileManager::read_page_header(uint32_t page_number) {
    PageHeader header;
    seek_to_page(page_number);
    file.read(reinterpret_cast<char*>(&header), sizeof(PageHeader));
    if (!file) {
        throw std::runtime_error("Failed to read page header " + std::to_string(page_number));
    }
    return header;
}

void FileManager::write_page_header(uint32_t page_number, const PageHeader& header) {
    seek_to_page(page_number);
    file.write(reinterpret_cast<const char*>(&header), sizeof(PageHeader));
    if (!file) {
        throw std::runtime_error("Failed to write page header " + std::to_string(page_number));
    }
    file.flush();
}

uint32_t FileManager::allocate_page(const std::string& table_name) {
    file.seekg(0, std::ios::end);
    size_t file_size = get_file_size();
    uint32_t page_number = static_cast<uint32_t>(file_size / PAGE_SIZE);

    std::vector<char> empty_page(PAGE_SIZE, 0);
    PageHeader header;
    header.page_number = page_number;
    if (!table_name.empty()) {
        size_t len = std::min(table_name.size(), static_cast<size_t>(MAX_TABLE_NAME - 1));
        memcpy(header.table_name, table_name.c_str(), len);
        header.table_name[len] = '\0';
    }
    header.free_space = PAGE_SIZE - sizeof(PageHeader);
    header.write_ptr = sizeof(PageHeader);
    header.is_available = true;

    memcpy(empty_page.data(), &header, sizeof(PageHeader));
    write_page(page_number, empty_page.data());

    return page_number;
}

void FileManager::update_next_page(uint32_t page_number, uint32_t next_page) {
    PageHeader header = read_page_header(page_number);
    header.next_page = next_page;
    write_page_header(page_number, header);
}

void FileManager::seek_to_page(uint32_t page_number) {
    std::streampos pos = static_cast<std::streampos>(page_number) * PAGE_SIZE;
    if (pos < 0) {
        throw std::runtime_error("Invalid page number: " + std::to_string(page_number));
    }
    file.seekg(pos);
    file.seekp(pos);

    if (!file) {
        throw std::runtime_error("Failed to seek to page " + std::to_string(page_number));
    }
}