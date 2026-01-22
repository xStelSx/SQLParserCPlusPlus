#include "table.h"
#include <stdexcept>
#include <cstring>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <chrono>

Table::Table(const std::string & n, const Schema & s, std::shared_ptr<FileManager> fm)
    : name(n), schema(s), file_manager(fm), first_page(0), last_page(0) {
    row_positions.clear();
}

const std::string& Table::get_name() const {
    return name;
}

const Schema& Table::get_schema() const {
    return schema;
}

void Table::insert(const Row& row) {
    uint32_t total_row_size = sizeof(RowHeader) + schema.get_row_size();

    if (total_row_size > PAGE_SIZE - sizeof(PageHeader)) {
        throw std::runtime_error("Row is too large to fit in a page");
    }

    if (first_page == 0) {
        first_page = file_manager->allocate_page(name);
        last_page = first_page;
    }

    PageHeader header = file_manager->read_page_header(last_page);

    if (header.free_space >= total_row_size) {
        // Запоминаем позицию для быстрого удаления
        uint32_t current_position = header.write_ptr;

        // Записываем строку на текущую страницу
        std::vector<char> page(PAGE_SIZE, 0);
        file_manager->read_page(last_page, page.data());

        // Создаем заголовок строки
        RowHeader row_header(row.is_available(), total_row_size);

        // Копируем заголовок строки
        memcpy(page.data() + current_position, &row_header, sizeof(RowHeader));

        // Копируем данные строки
        const auto& row_data = row.get_data();
        memcpy(page.data() + current_position + sizeof(RowHeader),
            row_data.data(), schema.get_row_size());

        // Обновляем заголовок страницы
        PageHeader* page_header = reinterpret_cast<PageHeader*>(page.data());
        page_header->write_ptr += total_row_size;
        page_header->free_space -= total_row_size;

        file_manager->write_page(last_page, page.data());

        // Обновляем индексы
        uint64_t position = calculate_position(last_page, current_position);
        update_indexes_for_row(row, position, false);

        // Сохраняем позицию для O(1) удаления
        int32_t row_id = extract_row_id(row);
        if (row_id != -1) {
            row_positions[row_id] = { last_page, current_position };
            std::cout << "[TABLE] Saved position for row ID " << row_id
                << " at page " << last_page << ", offset " << current_position << std::endl;
        }
    }
    else {
        // Создаем новую страницу
        uint32_t new_page = file_manager->allocate_page(name);
        file_manager->update_next_page(last_page, new_page);
        last_page = new_page;

        header = file_manager->read_page_header(last_page);

        // Запоминаем позицию для быстрого удаления
        uint32_t current_position = header.write_ptr;

        std::vector<char> page(PAGE_SIZE, 0);
        file_manager->read_page(last_page, page.data());

        // Создаем заголовок строки
        RowHeader row_header(row.is_available(), total_row_size);

        // Копируем заголовок строки
        memcpy(page.data() + current_position, &row_header, sizeof(RowHeader));

        // Копируем данные строки
        const auto& row_data = row.get_data();
        memcpy(page.data() + current_position + sizeof(RowHeader),
            row_data.data(), schema.get_row_size());

        // Обновляем заголовок страницы
        PageHeader* page_header = reinterpret_cast<PageHeader*>(page.data());
        page_header->write_ptr += total_row_size;
        page_header->free_space -= total_row_size;

        file_manager->write_page(last_page, page.data());

        // Обновляем индексы
        uint64_t position = calculate_position(last_page, current_position);
        update_indexes_for_row(row, position, false);

        // Сохраняем позицию для O(1) удаления
        int32_t row_id = extract_row_id(row);
        if (row_id != -1) {
            row_positions[row_id] = { last_page, current_position };
            std::cout << "[TABLE] Saved position for row ID " << row_id
                << " at page " << last_page << ", offset " << current_position << std::endl;
        }
    }
}

std::vector<Row> Table::select(std::function<bool(const Row&)> condition) const {
    std::vector<Row> result;

    if (first_page == 0) return result;

    uint32_t current_page = first_page;
    uint32_t row_data_size = schema.get_row_size();

    while (current_page != 0) {
        PageHeader header = file_manager->read_page_header(current_page);

        if (header.write_ptr <= sizeof(PageHeader)) {
            current_page = header.next_page;
            continue;
        }

        uint32_t position = sizeof(PageHeader);
        while (position < header.write_ptr) {
            if (position + sizeof(RowHeader) > PAGE_SIZE) {
                break;
            }

            Row row(&schema);
            try {
                read_row_from_page(row, current_page, position);

                if (row.is_available() && (!condition || condition(row))) {
                    result.push_back(row);
                }
            }
            catch (const std::exception& e) {
                std::cerr << "Error reading row at page " << current_page
                    << ", position " << position << ": " << e.what() << std::endl;
                break;
            }

            // Получаем фактический размер строки из заголовка
            std::vector<char> page(PAGE_SIZE);
            file_manager->read_page(current_page, page.data());

            RowHeader row_header;
            memcpy(&row_header, page.data() + position, sizeof(RowHeader));

            if (row_header.row_size == 0) {
                // Защита от бесконечного цикла
                position += sizeof(RowHeader) + row_data_size;
            }
            else {
                position += row_header.row_size;
            }
        }

        current_page = header.next_page;
    }

    return result;
}

size_t Table::update(std::function<bool(const Row&)> condition,
    std::function<void(Row&)> updater) {
    size_t updated = 0;

    if (first_page == 0) return updated;

    uint32_t current_page = first_page;
    uint32_t row_data_size = schema.get_row_size();

    while (current_page != 0) {
        PageHeader header = file_manager->read_page_header(current_page);

        if (header.write_ptr <= sizeof(PageHeader)) {
            current_page = header.next_page;
            continue;
        }

        uint32_t position = sizeof(PageHeader);
        std::vector<char> page(PAGE_SIZE);
        file_manager->read_page(current_page, page.data());

        while (position < header.write_ptr) {
            if (position + sizeof(RowHeader) > PAGE_SIZE) {
                break;
            }

            RowHeader row_header;
            memcpy(&row_header, page.data() + position, sizeof(RowHeader));

            if (row_header.is_available) {
                Row row(&schema);
                memcpy(row.get_data().data(),
                    page.data() + position + sizeof(RowHeader),
                    row_data_size);

                if (!condition || condition(row)) {
                    // Сначала удаляем из индексов
                    uint64_t pos = calculate_position(current_page, position);
                    update_indexes_for_row(row, pos, true);

                    // Обновляем строку
                    updater(row);

                    // Перезаписываем строку
                    memcpy(page.data() + position + sizeof(RowHeader),
                        row.get_data().data(),
                        row_data_size);

                    // Добавляем обратно в индексы
                    update_indexes_for_row(row, pos, false);

                    updated++;
                }
            }

            if (row_header.row_size == 0) {
                position += sizeof(RowHeader) + row_data_size;
            }
            else {
                position += row_header.row_size;
            }
        }

        // Записываем обновленную страницу
        file_manager->write_page(current_page, page.data());
        current_page = header.next_page;
    }

    return updated;
}

size_t Table::delete_rows(std::function<bool(const Row&)> condition) {
    size_t deleted = 0;

    if (first_page == 0) return deleted;

    uint32_t current_page = first_page;
    uint32_t row_data_size = schema.get_row_size();

    while (current_page != 0) {
        PageHeader header = file_manager->read_page_header(current_page);

        if (header.write_ptr <= sizeof(PageHeader)) {
            current_page = header.next_page;
            continue;
        }

        uint32_t position = sizeof(PageHeader);
        std::vector<char> page(PAGE_SIZE);
        file_manager->read_page(current_page, page.data());

        while (position < header.write_ptr) {
            if (position + sizeof(RowHeader) > PAGE_SIZE) {
                break;
            }

            RowHeader row_header;
            memcpy(&row_header, page.data() + position, sizeof(RowHeader));

            if (row_header.is_available) {
                Row row(&schema);
                memcpy(row.get_data().data(),
                    page.data() + position + sizeof(RowHeader),
                    row_data_size);

                if (!condition || condition(row)) {
                    // Удаляем из индексов
                    uint64_t pos = calculate_position(current_page, position);
                    update_indexes_for_row(row, pos, true);

                    // Удаляем из карты позиций
                    int32_t row_id = extract_row_id(row);
                    if (row_id != -1) {
                        row_positions.erase(row_id);
                    }

                    // Помечаем как удаленную
                    row_header.is_available = false;
                    memcpy(page.data() + position, &row_header, sizeof(RowHeader));

                    deleted++;
                }
            }

            if (row_header.row_size == 0) {
                position += sizeof(RowHeader) + row_data_size;
            }
            else {
                position += row_header.row_size;
            }
        }

        // Записываем обновленную страницу
        file_manager->write_page(current_page, page.data());
        current_page = header.next_page;
    }

    std::cout << "[TABLE] Deleted " << deleted << " rows using O(n) method" << std::endl;
    return deleted;
}

Row Table::create_row() const {
    return Row(&schema);
}

bool Table::create_index(const std::string& column_name) {
    std::cout << "[TABLE] Creating index on column: " << column_name << std::endl;

    if (indexes.find(column_name) != indexes.end()) {
        std::cout << "[TABLE] Index already exists on column: " << column_name << std::endl;
        return false;
    }

    const Column* col = schema.get_column(column_name);
    if (!col) {
        std::cout << "[TABLE] Column not found: " << column_name << std::endl;
        return false;
    }

    // Проверяем, поддерживается ли тип для индекса
    if (col->type != DataType::INTEGER && col->type != DataType::VARCHAR) {
        std::cout << "[TABLE] Index only supported for INTEGER and VARCHAR columns" << std::endl;
        return false;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    auto index = std::make_shared<Index>(column_name, col->type);
    indexes[column_name] = index;

    // Перестраиваем индекс для всех существующих строк
    rebuild_all_indexes();

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

    std::cout << "[TABLE] Index created in " << duration.count() << " μs" << std::endl;
    std::cout << "[TABLE] Index size: " << index->size() << " entries" << std::endl;

    return true;
}

bool Table::drop_index(const std::string& column_name) {
    std::cout << "[TABLE] Dropping index on column: " << column_name << std::endl;

    size_t removed = indexes.erase(column_name);
    if (removed > 0) {
        std::cout << "[TABLE] Index dropped successfully" << std::endl;
        return true;
    }
    else {
        std::cout << "[TABLE] Index not found" << std::endl;
        return false;
    }
}

std::vector<Row> Table::select_by_index(const std::string& column_name, int32_t value) const {
    auto it = indexes.find(column_name);
    if (it == indexes.end()) {
        return {}; // Индекс не существует
    }

    std::vector<Row> result;
    auto positions = it->second->find(value);

    for (uint64_t position : positions) {
        // Декодируем позицию: старшие 32 бита - номер страницы, младшие 32 бита - смещение
        uint32_t page_num = static_cast<uint32_t>(position >> 32);
        uint32_t offset = static_cast<uint32_t>(position & 0xFFFFFFFF);

        try {
            Row row(&schema);
            read_row_from_page(row, page_num, offset);
            if (row.is_available()) {
                result.push_back(row);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Error reading row at position " << position
                << ": " << e.what() << std::endl;
        }
    }

    return result;
}

std::vector<Row> Table::select_by_index(const std::string& column_name,
    const std::string& value) const {
    auto it = indexes.find(column_name);
    if (it == indexes.end()) {
        return {}; // Индекс не существует
    }

    std::vector<Row> result;
    auto positions = it->second->find(value);

    for (uint64_t position : positions) {
        // Декодируем позицию: старшие 32 бита - номер страницы, младшие 32 бита - смещение
        uint32_t page_num = static_cast<uint32_t>(position >> 32);
        uint32_t offset = static_cast<uint32_t>(position & 0xFFFFFFFF);

        try {
            Row row(&schema);
            read_row_from_page(row, page_num, offset);
            if (row.is_available()) {
                result.push_back(row);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Error reading row at position " << position
                << ": " << e.what() << std::endl;
        }
    }

    return result;
}

uint32_t Table::get_row_count() const {
    uint32_t count = 0;
    uint32_t current_page = first_page;

    while (current_page != 0) {
        PageHeader header = file_manager->read_page_header(current_page);

        uint32_t position = sizeof(PageHeader);
        uint32_t row_data_size = schema.get_row_size();

        std::vector<char> page(PAGE_SIZE);
        file_manager->read_page(current_page, page.data());

        while (position < header.write_ptr) {
            if (position + sizeof(RowHeader) > PAGE_SIZE) {
                break;
            }

            RowHeader row_header;
            memcpy(&row_header, page.data() + position, sizeof(RowHeader));

            if (row_header.is_available) {
                count++;
            }

            if (row_header.row_size == 0) {
                position += sizeof(RowHeader) + row_data_size;
            }
            else {
                position += row_header.row_size;
            }
        }

        current_page = header.next_page;
    }

    return count;
}

void Table::rebuild_all_indexes() {
    // Очищаем все существующие индексы
    for (auto& pair : indexes) {
        // В простейшей реализации мы просто создаем новый индекс
        const Column* col = schema.get_column(pair.first);
        if (col) {
            pair.second = std::make_shared<Index>(pair.first, col->type);
        }
    }

    // Перестраиваем индексы, читая все строки
    if (first_page == 0) return;

    uint32_t current_page = first_page;
    uint32_t row_data_size = schema.get_row_size();

    while (current_page != 0) {
        PageHeader header = file_manager->read_page_header(current_page);

        if (header.write_ptr <= sizeof(PageHeader)) {
            current_page = header.next_page;
            continue;
        }

        uint32_t position = sizeof(PageHeader);
        std::vector<char> page(PAGE_SIZE);
        file_manager->read_page(current_page, page.data());

        while (position < header.write_ptr) {
            if (position + sizeof(RowHeader) > PAGE_SIZE) {
                break;
            }

            RowHeader row_header;
            memcpy(&row_header, page.data() + position, sizeof(RowHeader));

            if (row_header.is_available) {
                Row row(&schema);
                memcpy(row.get_data().data(),
                    page.data() + position + sizeof(RowHeader),
                    row_data_size);

                uint64_t pos = calculate_position(current_page, position);
                update_indexes_for_row(row, pos, false);
            }

            if (row_header.row_size == 0) {
                position += sizeof(RowHeader) + row_data_size;
            }
            else {
                position += row_header.row_size;
            }
        }

        current_page = header.next_page;
    }
}

void Table::write_row_to_page(const Row& row, uint32_t page_num, uint32_t position) {
    uint32_t row_data_size = schema.get_row_size();
    uint32_t total_row_size = sizeof(RowHeader) + row_data_size;

    if (position + total_row_size > PAGE_SIZE) {
        throw std::runtime_error("Row exceeds page boundary");
    }

    std::vector<char> page(PAGE_SIZE, 0);
    file_manager->read_page(page_num, page.data());

    // Создаем заголовок строки
    RowHeader row_header(row.is_available(), total_row_size);

    // Копируем заголовок строки
    memcpy(page.data() + position, &row_header, sizeof(RowHeader));

    // Копируем данные строки
    const auto& row_data = row.get_data();
    memcpy(page.data() + position + sizeof(RowHeader),
        row_data.data(), row_data_size);

    // Обновляем заголовок страницы
    PageHeader* page_header = reinterpret_cast<PageHeader*>(page.data());
    page_header->write_ptr += total_row_size;
    page_header->free_space -= total_row_size;

    file_manager->write_page(page_num, page.data());
}

void Table::read_row_from_page(Row& row, uint32_t page_num, uint32_t position) const {
    if (position + sizeof(RowHeader) > PAGE_SIZE) {
        throw std::runtime_error("Row header position out of bounds");
    }

    std::vector<char> page(PAGE_SIZE);
    file_manager->read_page(page_num, page.data());

    // Читаем заголовок строки
    RowHeader row_header;
    memcpy(&row_header, page.data() + position, sizeof(RowHeader));

    if (!row_header.is_available) {
        row.mark_deleted();
    }
    else {
        row.mark_available();
    }

    // Проверяем, что данные строки помещаются в страницу
    uint32_t data_position = position + sizeof(RowHeader);
    uint32_t expected_data_size = row_header.row_size - sizeof(RowHeader);

    if (data_position + expected_data_size > PAGE_SIZE) {
        throw std::runtime_error("Row data exceeds page boundary");
    }

    // Копируем данные строки
    auto& row_data = row.get_data();
    uint32_t copy_size = std::min(static_cast<uint32_t>(row_data.size()), expected_data_size);

    memcpy(row_data.data(),
        page.data() + data_position,
        copy_size);
}

uint64_t Table::calculate_position(uint32_t page_num, uint32_t offset) const {
    return (static_cast<uint64_t>(page_num) << 32) | offset;
}

void Table::update_indexes_for_row(const Row& row, uint64_t position, bool is_delete) {
    for (const auto& col : schema) {
        auto it = indexes.find(col.name);
        if (it != indexes.end()) {
            std::shared_ptr<Index> index = it->second;

            if (is_delete) {
                // Удаляем из индекса
                switch (col.type) {
                case DataType::INTEGER:
                    index->remove_entry(row.get_int(col.name), position);
                    break;
                case DataType::BOOLEAN:
                    index->remove_entry(row.get_bool(col.name) ? 1 : 0, position);
                    break;
                case DataType::VARCHAR:
                    index->remove_entry(row.get_string(col.name), position);
                    break;
                case DataType::DOUBLE:
                    // Для double используем приведение к int (упрощенно)
                    index->remove_entry(static_cast<int32_t>(row.get_double(col.name)), position);
                    break;
                }
            }
            else {
                // Добавляем в индекс
                switch (col.type) {
                case DataType::INTEGER:
                    index->add_entry(row.get_int(col.name), position);
                    break;
                case DataType::BOOLEAN:
                    index->add_entry(row.get_bool(col.name) ? 1 : 0, position);
                    break;
                case DataType::VARCHAR:
                    index->add_entry(row.get_string(col.name), position);
                    break;
                case DataType::DOUBLE:
                    // Для double используем приведение к int (упрощенно)
                    index->add_entry(static_cast<int32_t>(row.get_double(col.name)), position);
                    break;
                }
            }
        }
    }
}

bool Table::delete_row_by_id(int32_t id) {
    std::cout << "[TABLE] Attempting O(1) delete for row ID: " << id << std::endl;

    auto start_time = std::chrono::high_resolution_clock::now();

    auto it = row_positions.find(id);
    if (it == row_positions.end()) {
        std::cout << "[TABLE] Row with ID " << id << " not found in position map" << std::endl;

        // Fallback: попробуем найти через обычный поиск
        std::cout << "[TABLE] Falling back to O(n) search..." << std::endl;
        return delete_rows([id](const Row& row) {
            int32_t row_id = -1;
            // Пытаемся найти ID в строке
            try {
                // Проверяем различные возможные имена ID
                const std::string possible_id_names[] = { "id", "ID", "Id", "row_id", "rowid" };
                for (const auto& id_name : possible_id_names) {
                    const Column* col = row.get_schema()->get_column(id_name);
                    if (col && col->type == DataType::INTEGER) {
                        row_id = row.get_int(id_name);
                        break;
                    }
                }
            }
            catch (...) {
                return false;
            }
            return row_id == id;
            }) > 0;
    }

    auto [page_num, offset] = it->second;

    auto mid_time = std::chrono::high_resolution_clock::now();
    auto find_duration = std::chrono::duration_cast<std::chrono::microseconds>(mid_time - start_time);

    bool success = delete_row_by_position(page_num, offset);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto total_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

    std::cout << "[TABLE] O(1) delete timing - Find: " << find_duration.count()
        << " μs, Total: " << total_duration.count() << " μs" << std::endl;

    return success;
}

bool Table::delete_row_by_position(uint32_t page_num, uint32_t offset) {
    try {
        std::cout << "[TABLE] Deleting row at page " << page_num << ", offset " << offset << std::endl;

        // Читаем страницу
        std::vector<char> page(PAGE_SIZE);
        file_manager->read_page(page_num, page.data());

        // Проверяем, что позиция валидна
        if (offset + sizeof(RowHeader) > PAGE_SIZE) {
            std::cout << "[TABLE] Invalid offset for deletion" << std::endl;
            return false;
        }

        // Помечаем строку как удаленную
        RowHeader* row_header = reinterpret_cast<RowHeader*>(page.data() + offset);
        if (!row_header->is_available) {
            std::cout << "[TABLE] Row already deleted" << std::endl;
            return false;
        }

        row_header->is_available = false;

        // Читаем строку для обновления индексов
        Row row(&schema);
        read_row_from_page(row, page_num, offset);

        // Обновляем индексы
        uint64_t position = calculate_position(page_num, offset);
        update_indexes_for_row(row, position, true);

        // Удаляем из карты позиций
        int32_t row_id = extract_row_id(row);
        if (row_id != -1) {
            row_positions.erase(row_id);
            std::cout << "[TABLE] Removed row ID " << row_id << " from position map" << std::endl;
        }

        // Записываем страницу обратно
        file_manager->write_page(page_num, page.data());

        std::cout << "[TABLE] Successfully deleted row at page " << page_num
            << ", offset " << offset << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "[TABLE] Error deleting row: " << e.what() << std::endl;
        return false;
    }
}

int32_t Table::extract_row_id(const Row& row) const {
    // Пытаемся найти столбец с именем 'id', 'ID', или содержащий 'id'
    const std::string possible_id_names[] = { "id", "ID", "Id", "row_id", "rowid" };

    for (const auto& id_name : possible_id_names) {
        const Column* col = schema.get_column(id_name);
        if (col && col->type == DataType::INTEGER) {
            try {
                return row.get_int(id_name);
            }
            catch (...) {
                continue;
            }
        }
    }

    // Проверяем все целочисленные столбцы на наличие значения, которое может быть ID
    for (const auto& col : schema) {
        if (col.type == DataType::INTEGER) {
            try {
                int32_t value = row.get_int(col.name);
                // Эвристика: предполагаем, что ID положительные и относительно небольшие
                if (value > 0 && value < 1000000) {
                    std::cout << "[TABLE] Using column '" << col.name << "' as ID with value " << value << std::endl;
                    return value;
                }
            }
            catch (...) {
                continue;
            }
        }
    }

    return -1; // ID не найден
}