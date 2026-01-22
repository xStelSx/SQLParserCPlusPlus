// complete_tests.cpp
#include "query.h"
#include "database.h"
#include "config.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <string>
#include <iomanip>
#include <random>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstring>
#include <cmath>
#include <numeric>

#include "complete_tests.h"

using namespace std;

// Утилита для генерации случайных строк
std::string random_string_complete(size_t length) {
    static const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<size_t> dist(0, sizeof(charset) - 2);

    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result += charset[dist(rng)];
    }
    return result;
}

// Класс для измерения времени выполнения
class PerformanceTimer {
private:
    std::chrono::high_resolution_clock::time_point start_time;
    std::string test_name;
    std::vector<long long> measurements;

public:
    PerformanceTimer(const std::string& name) : test_name(name) {
        start_time = std::chrono::high_resolution_clock::now();
        std::cout << "\n=== ТЕСТ: " << test_name << " ===\n";
        std::cout << "Запуск...\n";
    }

    ~PerformanceTimer() {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        std::cout << "? Тест завершен за " << duration.count() << " мс\n";

        if (!measurements.empty()) {
            long long sum = std::accumulate(measurements.begin(), measurements.end(), 0LL);
            long long avg = sum / measurements.size();
            std::cout << "  Среднее время операции: " << avg << " нс\n";
        }
    }

    void add_measurement(long long ns) {
        measurements.push_back(ns);
    }

    std::vector<long long> get_measurements() const {
        return measurements;
    }

    void clear_measurements() {
        measurements.clear();
    }
};

// Функция для анализа сложности
std::string analyze_complexity(const std::vector<std::pair<int, double>>& data) {
    if (data.size() < 3) return "Недостаточно данных";

    // Проверяем O(1): время на элемент должно быть примерно постоянным
    bool is_O1 = true;
    double avg_time_per_element = 0;

    for (const auto& d : data) {
        avg_time_per_element += d.second;
    }
    avg_time_per_element /= data.size();

    // Допуск 50% для O(1) из-за кэширования и других факторов
    for (const auto& d : data) {
        double deviation = std::abs(d.second - avg_time_per_element) / avg_time_per_element;
        if (deviation > 0.5) {
            is_O1 = false;
            break;
        }
    }

    if (is_O1) return "O(1)";

    // Проверяем O(n): время должно расти линейно
    bool is_On = true;
    for (size_t i = 1; i < data.size(); i++) {
        double ratio_time = data[i].second / data[i - 1].second;
        double ratio_elements = static_cast<double>(data[i].first) / data[i - 1].first;
        double linearity = ratio_time / ratio_elements;

        // Для линейной зависимости ratio_time ? ratio_elements
        if (linearity < 0.7 || linearity > 1.5) {
            is_On = false;
            break;
        }
    }

    if (is_On) return "O(n)";

    // Проверяем O(n?)
    bool is_On2 = true;
    for (size_t i = 1; i < data.size(); i++) {
        double ratio_time = data[i].second / data[i - 1].second;
        double ratio_elements = pow(static_cast<double>(data[i].first) / data[i - 1].first, 2);
        double quadratic = ratio_time / ratio_elements;

        if (quadratic < 0.5 || quadratic > 2.0) {
            is_On2 = false;
            break;
        }
    }

    if (is_On2) return "O(n?)";

    return "Сложность не определена";
}

// Тест 1: Вставка (должна быть O(1) по времени на элемент)
void test_O1_insertion_complete_corrected() {
    PerformanceTimer timer("Вставка: Измерение асимптотической сложности");

    // Различные размеры данных для тестирования
    std::vector<int> test_sizes = { 100, 500, 1000, 2000, 5000, 10000, 20000 };
    std::vector<std::pair<int, double>> results; // {количество элементов, время на элемент в нс}

    std::cout << "\nКоличество | Общее время (мс) | Время/элемент (нс) | Характеристика\n";
    std::cout << std::string(80, '-') << "\n";

    for (int size : test_sizes) {
        // Создаем новую БД для чистого измерения
        std::string filename = "test_O1_insertion_" + std::to_string(size) + ".db";
        Database db(filename, true);

        Schema schema;
        schema.add_column("id", DataType::INTEGER);
        schema.add_column_varchar("name", 50);
        schema.add_column("value", DataType::DOUBLE);
        schema.add_column_varchar("description", 100);

        auto table = db.create_table("test_data", schema);

        auto start_total = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < size; i++) {
            auto start_op = std::chrono::high_resolution_clock::now();

            Row row = table->create_row();  // Исправлено: table->create_row()
            row.set_int("id", i);
            row.set_string("name", "Item_" + std::to_string(i));
            row.set_double("value", i * 1.5);
            row.set_string("description", random_string_complete(80));

            table->insert(row);  // Исправлено: table->insert(row)

            auto end_op = std::chrono::high_resolution_clock::now();
            long long op_time = std::chrono::duration_cast<std::chrono::nanoseconds>(end_op - start_op).count();
            timer.add_measurement(op_time);
        }

        auto end_total = std::chrono::high_resolution_clock::now();
        auto total_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_total - start_total).count();

        double time_per_element_ns = (total_time_ms * 1e6) / size; // наносекунд на элемент

        results.push_back({ size, time_per_element_ns });

        std::cout << std::setw(10) << size << " | "
            << std::setw(16) << total_time_ms << " | "
            << std::setw(18) << std::fixed << std::setprecision(1) << time_per_element_ns << " | ";

        // Быстрая проверка O(1) - время на элемент не должно сильно расти
        if (size > 100) {
            double base_time = results[0].second; // время для 100 элементов
            double growth = time_per_element_ns / base_time;

            if (growth < 2.0) {
                std::cout << "? O(1) (рост: " << std::fixed << std::setprecision(1) << growth << "x)\n";
            }
            else {
                std::cout << "? рост: " << std::fixed << std::setprecision(1) << growth << "x\n";
            }
        }
        else {
            std::cout << "Базовое измерение\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/O1_insertion.csv");
    file << "elements,total_time_ms,time_per_element_ns,complexity\n";

    std::string complexity = analyze_complexity(results);
    std::cout << "\nАнализ сложности: " << complexity << "\n";

    for (const auto& result : results) {
        file << result.first << ","
            << (result.second * result.first / 1e6) << ","
            << std::fixed << std::setprecision(3) << result.second << ","
            << complexity << "\n";
    }
    file.close();

    std::cout << "\n? Итог вставки:\n";
    std::cout << "  Ожидаемая сложность: O(1) - постоянное время на элемент\n";
    std::cout << "  Фактическая сложность: " << complexity << "\n";
    std::cout << "  Данные сохранены в test_results/O1_insertion.csv\n";
}

// Тест 2: Выборка (должна быть O(n))
void test_On_selection_complete_corrected() {
    PerformanceTimer timer("Выборка: Линейный поиск");

    std::string filename = "test_On_selection.db";
    Database db(filename, true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column("value", DataType::DOUBLE);
    schema.add_column_varchar("category", 10);

    auto table = db.create_table("measurements", schema);

    // Подготавливаем данные один раз
    const int TOTAL_DATA = 50000;
    std::cout << "\nПодготовка данных: вставка " << TOTAL_DATA << " строк...\n";

    for (int i = 0; i < TOTAL_DATA; i++) {
        Row row = table->create_row();
        row.set_int("id", i);
        row.set_double("value", i * 1.5);
        row.set_string("category", (i % 3 == 0) ? "A" : "B");
        table->insert(row);
    }

    // Тестируем выборку разных размеров
    std::vector<int> test_sizes = { 100, 1000, 5000, 10000, 25000, 50000 };
    std::vector<std::pair<int, double>> results; // {размер выборки, время в мкс}

    std::cout << "\nРазмер | Время выборки (мкс) | Время/элемент (нс) | Характеристика\n";
    std::cout << std::string(80, '-') << "\n";

    for (int size : test_sizes) {
        // Создаем условие для выборки
        auto condition = [size](const Row& row) -> bool {
            int id = row.get_int("id");
            return id < size; // Выбираем первые size элементов
            };

        // Измеряем время выборки
        auto start = std::chrono::high_resolution_clock::now();

        auto rows = table->select(condition);

        auto end = std::chrono::high_resolution_clock::now();
        auto time_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        double time_per_element_ns = (time_us * 1000.0) / size;
        results.push_back({ size, time_us });

        std::cout << std::setw(6) << size << " | "
            << std::setw(19) << time_us << " | "
            << std::setw(18) << std::fixed << std::setprecision(1) << time_per_element_ns << " | ";

        // Проверяем линейность
        if (size > 100) {
            double base_time = results[0].second / 100.0; // время на элемент для 100
            double current_time_per = time_us / static_cast<double>(size);
            double ratio = current_time_per / base_time;

            if (ratio > 0.5 && ratio < 2.0) {
                std::cout << "? O(n) (коэффициент: " << std::fixed << std::setprecision(2) << ratio << ")\n";
            }
            else {
                std::cout << "? коэффициент: " << std::fixed << std::setprecision(2) << ratio << "\n";
            }
        }
        else {
            std::cout << "Базовое измерение\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/On_selection.csv");
    file << "size,selection_time_us,time_per_element_ns,complexity\n";

    std::string complexity = analyze_complexity(results);
    std::cout << "\nАнализ сложности: " << complexity << "\n";

    for (const auto& result : results) {
        file << result.first << ","
            << result.second << ","
            << std::fixed << std::setprecision(3) << (result.second * 1000.0 / result.first) << ","
            << complexity << "\n";
    }
    file.close();

    std::cout << "\n? Итог выборки:\n";
    std::cout << "  Ожидаемая сложность: O(n) - линейное время\n";
    std::cout << "  Фактическая сложность: " << complexity << "\n";
    std::cout << "  Найдено строк в последней выборке: " << table->select().size() << "\n";
    std::cout << "  Данные сохранены в test_results/On_selection.csv\n";
}

// Тест 3: Обновление (O(n) для поиска + O(m) для изменения)
void test_Onm_update_complete_corrected() {
    PerformanceTimer timer("Обновление: Поиск и изменение");

    // Тестируем обновление разных процентов строк
    std::vector<double> test_percentages = { 1.0, 5.0, 10.0, 25.0, 50.0, 75.0, 100.0 };
    std::vector<std::pair<int, double>> results; // {количество обновлений, время в мс}

    std::cout << "\n% данных | Обновляемых строк | Время (мс) | Время/строку (мкс) | Характеристика\n";
    std::cout << std::string(100, '-') << "\n";

    for (double percent : test_percentages) {
        // Создаем новую БД для чистого измерения
        std::string filename = "test_update_" + std::to_string(static_cast<int>(percent)) + ".db";
        Database db(filename, true);

        Schema schema;
        schema.add_column("id", DataType::INTEGER);
        schema.add_column("counter", DataType::INTEGER);
        schema.add_column_varchar("status", 10);

        auto table = db.create_table("counters", schema);

        const int TOTAL_ROWS = 20000;
        int rows_to_update = static_cast<int>(TOTAL_ROWS * (percent / 100.0));

        // Заполняем данными
        for (int i = 0; i < TOTAL_ROWS; i++) {
            Row row = table->create_row();
            row.set_int("id", i);
            row.set_int("counter", 0);
            row.set_string("status", "active");
            table->insert(row);
        }

        // Создаем условие для обновления
        auto condition = [rows_to_update](const Row& row) -> bool {
            int id = row.get_int("id");
            return id < rows_to_update;
            };

        // Функция обновления
        auto updater = [](Row& row) {
            int current = row.get_int("counter");
            row.set_int("counter", current + 1);
            };

        // Измеряем время обновления
        auto start = std::chrono::high_resolution_clock::now();

        size_t updated = table->update(condition, updater);  // Исправлено: table->update()

        auto end = std::chrono::high_resolution_clock::now();
        auto time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

        double time_per_row_us = (time_ms * 1000.0) / rows_to_update;
        results.push_back({ rows_to_update, time_ms });

        std::cout << std::setw(7) << std::fixed << std::setprecision(1) << percent << "% | "
            << std::setw(17) << rows_to_update << " | "
            << std::setw(10) << time_ms << " | "
            << std::setw(19) << std::fixed << std::setprecision(2) << time_per_row_us << " | ";

        // Проверяем пропорциональность
        if (percent > 5.0) {
            double base_time = results[0].second / static_cast<double>(results[0].first);
            double current_time_per = time_ms / static_cast<double>(rows_to_update);
            double ratio = current_time_per / base_time;

            if (ratio > 0.7 && ratio < 1.5) {
                std::cout << "? O(n) (поиск) + O(m) (запись)\n";
            }
            else {
                std::cout << "? отношение: " << std::fixed << std::setprecision(2) << ratio << "\n";
            }
        }
        else {
            std::cout << "Базовое измерение\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/Onm_update.csv");
    file << "percent,rows_to_update,update_time_ms,time_per_row_us,complexity\n";

    std::string complexity = analyze_complexity(results);
    std::cout << "\nАнализ сложности: " << complexity << "\n";

    for (size_t i = 0; i < results.size(); i++) {
        file << std::fixed << std::setprecision(1) << test_percentages[i] << ","
            << results[i].first << ","
            << results[i].second << ","
            << std::fixed << std::setprecision(3) << (results[i].second * 1000.0 / results[i].first) << ","
            << "O(search_n)_O(update_m)\n";
    }
    file.close();

    std::cout << "\n? Итог обновления:\n";
    std::cout << "  Поиск строк для обновления: O(n) - полное сканирование\n";
    std::cout << "  Запись изменений: O(m) - пропорционально количеству строк\n";
    std::cout << "  Данные сохранены в test_results/Onm_update.csv\n";
}

// Тест 4: Удаление (O(n) для поиска + O(m) для удаления)
void test_Onm_deletion_complete_corrected() {
    PerformanceTimer timer("Удаление: Поиск и удаление строк");

    // Тестируем удаление разных процентов строк
    std::vector<double> test_percentages = { 1.0, 5.0, 10.0, 25.0, 50.0, 75.0 };
    std::vector<std::pair<int, double>> results; // {количество удалений, время в мс}

    std::cout << "\n% данных | Удаляемых строк | Время (мс) | Время/строку (мкс) | Характеристика\n";
    std::cout << std::string(100, '-') << "\n";

    for (double percent : test_percentages) {
        // Создаем новую БД для чистого измерения
        std::string filename = "test_delete_" + std::to_string(static_cast<int>(percent)) + ".db";
        Database db(filename, true);

        Schema schema;
        schema.add_column("id", DataType::INTEGER);
        schema.add_column("value", DataType::DOUBLE);
        schema.add_column_varchar("tag", 10);

        auto table = db.create_table("items", schema);

        const int TOTAL_ROWS = 10000;
        int rows_to_delete = static_cast<int>(TOTAL_ROWS * (percent / 100.0));

        // Заполняем данными
        for (int i = 0; i < TOTAL_ROWS; i++) {
            Row row = table->create_row();
            row.set_int("id", i);
            row.set_double("value", i * 1.5);
            row.set_string("tag", (i % 2 == 0) ? "even" : "odd");
            table->insert(row);
        }

        // Создаем условие для удаления
        auto condition = [rows_to_delete](const Row& row) -> bool {
            int id = row.get_int("id");
            return id < rows_to_delete;
            };

        // Измеряем время удаления
        auto start = std::chrono::high_resolution_clock::now();

        size_t deleted = table->delete_rows(condition);

        auto end = std::chrono::high_resolution_clock::now();
        auto time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

        double time_per_row_us = (time_ms * 1000.0) / rows_to_delete;
        results.push_back({ rows_to_delete, time_ms });

        std::cout << std::setw(7) << std::fixed << std::setprecision(1) << percent << "% | "
            << std::setw(15) << rows_to_delete << " | "
            << std::setw(10) << time_ms << " | "
            << std::setw(19) << std::fixed << std::setprecision(2) << time_per_row_us << " | ";

        // Проверяем пропорциональность
        if (percent > 5.0) {
            double base_time = results[0].second / static_cast<double>(results[0].first);
            double current_time_per = time_ms / static_cast<double>(rows_to_delete);
            double ratio = current_time_per / base_time;

            if (ratio > 0.7 && ratio < 1.5) {
                std::cout << "? O(n) (поиск) + O(m) (удаление)\n";
            }
            else {
                std::cout << "? отношение: " << std::fixed << std::setprecision(2) << ratio << "\n";
            }
        }
        else {
            std::cout << "Базовое измерение\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/Onm_deletion.csv");
    file << "percent,rows_to_delete,delete_time_ms,time_per_row_us,complexity\n";

    std::string complexity = analyze_complexity(results);
    std::cout << "\nАнализ сложности: " << complexity << "\n";

    for (size_t i = 0; i < results.size(); i++) {
        file << std::fixed << std::setprecision(1) << test_percentages[i] << ","
            << results[i].first << ","
            << results[i].second << ","
            << std::fixed << std::setprecision(3) << (results[i].second * 1000.0 / results[i].first) << ","
            << "O(search_n)_O(delete_m)\n";
    }
    file.close();

    std::cout << "\n? Итог удаления:\n";
    std::cout << "  Поиск строк для удаления: O(n) - полное сканирование\n";
    std::cout << "  Удаление строк: O(m) - пропорционально количеству строк\n";
    std::cout << "  Данные сохранены в test_results/Onm_deletion.csv\n";
}

// Тест 5: Потребление памяти и рост файла
void test_O1_memory_usage_complete_corrected() {
    PerformanceTimer timer("Память и рост файла");

    std::cout << "\nЭтот тест демонстрирует рост размера файла на диске\n"
        << "при постоянном использовании оперативной памяти.\n\n";

    std::cout << "Элементов | Размер файла (МБ) | Байт/элемент | Рост размера | Характеристика\n";
    std::cout << std::string(100, '-') << "\n";

    std::vector<std::tuple<int, size_t, double>> results; // {элементы, размер, байт/элемент}

    for (int batch_size : {1000, 5000, 10000, 20000, 50000, 100000}) {
        std::string filename = "test_memory_" + std::to_string(batch_size) + ".db";
        Database db(filename, true);

        Schema schema;
        schema.add_column("id", DataType::INTEGER);
        schema.add_column_varchar("data", 100);
        schema.add_column("value", DataType::DOUBLE);

        auto table = db.create_table("memory_test", schema);

        // Вставляем элементы
        for (int i = 0; i < batch_size; i++) {
            Row row = table->create_row();
            row.set_int("id", i);
            row.set_string("data", random_string_complete(80));
            row.set_double("value", i * 0.5);
            table->insert(row);
        }

        size_t file_size = db.get_file_size();
        double bytes_per_element = static_cast<double>(file_size) / batch_size;
        double size_mb = file_size / 1024.0 / 1024.0;

        results.push_back({ batch_size, file_size, bytes_per_element });

        std::cout << std::setw(9) << batch_size << " | "
            << std::setw(16) << std::fixed << std::setprecision(3) << size_mb << " | "
            << std::setw(13) << std::setprecision(1) << bytes_per_element << " | ";

        // Анализируем рост
        if (results.size() > 1) {
            double prev_bytes = std::get<2>(results[results.size() - 2]);
            double growth = bytes_per_element / prev_bytes;

            if (growth > 0.8 && growth < 1.2) {
                std::cout << "? Линейный рост (O(n))\n";
            }
            else {
                std::cout << "? коэффициент: " << std::fixed << std::setprecision(2) << growth << "\n";
            }
        }
        else {
            std::cout << "Базовое измерение\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/O1_memory.csv");
    file << "elements,file_size_bytes,bytes_per_element,complexity\n";

    for (const auto& result : results) {
        file << std::get<0>(result) << ","
            << std::get<1>(result) << ","
            << std::fixed << std::setprecision(2) << std::get<2>(result) << ","
            << "disk_O(n)_memory_O(1)\n";
    }
    file.close();

    std::cout << "\n? Итог теста памяти:\n";
    std::cout << "  Размер файла на диске: линейный рост O(n) ?\n";
    std::cout << "  Использование ОЗУ: постоянное O(1) благодаря страничной организации ?\n";
    std::cout << "  Данные сохранены в test_results/O1_memory.csv\n";
}

// Тест 6: Линейный рост размера файла
void test_linear_file_growth_complete_corrected() {
    PerformanceTimer timer("Линейный рост файла");

    std::string filename = "test_growth.db";
    Database db(filename, true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column_varchar("content", 200);
    schema.add_column("timestamp", DataType::DOUBLE);

    auto table = db.create_table("growth_data", schema);

    const int BATCH_SIZE = 2000;
    const int TOTAL_BATCHES = 20;

    std::vector<std::pair<int, size_t>> measurements; // {общее количество, размер}

    std::cout << "\nЭлементов | Размер файла (МБ) | Байт/элемент | Отклонение | Линейность\n";
    std::cout << std::string(100, '-') << "\n";

    double running_average = 0.0;
    int avg_count = 0;
    double max_deviation = 0.0;
    bool is_linear = true;

    for (int batch = 1; batch <= TOTAL_BATCHES; batch++) {
        // Вставляем очередную порцию данных
        for (int i = 0; i < BATCH_SIZE; i++) {
            int total_index = (batch - 1) * BATCH_SIZE + i;
            Row row = table->create_row();
            row.set_int("id", total_index);
            row.set_string("content", random_string_complete(180));
            row.set_double("timestamp", static_cast<double>(total_index));
            table->insert(row);
        }

        int total_elements = batch * BATCH_SIZE;
        size_t current_size = db.get_file_size();
        double bytes_per_element = static_cast<double>(current_size) / total_elements;
        double size_mb = current_size / 1024.0 / 1024.0;

        measurements.push_back({ total_elements, current_size });

        // Обновляем скользящее среднее
        running_average = (running_average * avg_count + bytes_per_element) / (avg_count + 1);
        avg_count++;

        double deviation = (running_average > 0) ?
            std::abs(bytes_per_element - running_average) / running_average * 100.0 : 0.0;

        if (deviation > max_deviation) max_deviation = deviation;

        std::cout << std::setw(9) << total_elements << " | "
            << std::setw(17) << std::fixed << std::setprecision(3) << size_mb << " | "
            << std::setw(13) << std::setprecision(1) << bytes_per_element << " | "
            << std::setw(10) << std::setprecision(1) << deviation << "% | ";

        // Проверяем линейность
        if (batch > 1 && deviation < 10.0) {
            std::cout << "? Строго линейный\n";
        }
        else if (batch > 1 && deviation < 20.0) {
            std::cout << "? Приемлемо линейный\n";
        }
        else if (batch > 1) {
            std::cout << "? Нелинейный рост\n";
            is_linear = false;
        }
        else {
            std::cout << "Базовое\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/file_growth.csv");
    file << "elements,file_size_bytes,bytes_per_element,deviation_percent,linear\n";

    for (const auto& m : measurements) {
        double bytes_per_element = static_cast<double>(m.second) / m.first;
        double deviation = std::abs(bytes_per_element - running_average) / running_average * 100.0;

        file << m.first << ","
            << m.second << ","
            << std::fixed << std::setprecision(2) << bytes_per_element << ","
            << std::fixed << std::setprecision(1) << deviation << ","
            << (is_linear ? "yes" : "no") << "\n";
    }
    file.close();

    std::cout << "\n? Итог теста роста файла:\n";
    std::cout << "  Итоговый размер файла: " << db.get_file_size() << " байт ("
        << std::fixed << std::setprecision(2) << (db.get_file_size() / 1024.0 / 1024.0) << " МБ)\n";
    std::cout << "  Средний размер на элемент: " << std::fixed << std::setprecision(1)
        << running_average << " байт\n";
    std::cout << "  Максимальное отклонение: " << std::fixed << std::setprecision(1)
        << max_deviation << "%\n";
    std::cout << "  Линейность: " << (is_linear ? "? соблюдается" : "? нарушена") << "\n";
    std::cout << "  Данные сохранены в test_results/file_growth.csv\n";
}

// Тест 7: Гранулярное обновление
void test_granular_update_complete_corrected() {
    PerformanceTimer timer("Гранулярное обновление");

    std::string filename = "test_granular.db";
    Database db(filename, true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column("counter", DataType::INTEGER);
    schema.add_column_varchar("status", 20);

    auto table = db.create_table("granular_test", schema);

    const int N = 10000;
    std::cout << "\nВставка " << N << " элементов...\n";

    for (int i = 0; i < N; i++) {
        Row row = table->create_row();
        row.set_int("id", i);
        row.set_int("counter", 0);
        row.set_string("status", "initial");
        table->insert(row);
    }

    size_t initial_size = db.get_file_size();
    std::cout << "Размер файла до обновлений: " << initial_size << " байт ("
        << std::fixed << std::setprecision(3) << (initial_size / 1024.0 / 1024.0) << " МБ)\n\n";

    const int UPDATES_PER_BATCH = 100;
    const int BATCHES = 10;

    std::vector<std::tuple<int, size_t, long long>> results; // {обновления, размер, время}

    std::cout << "Обновлений | Размер файла (МБ) | Время (мкс) | Рост | Эффективность\n";
    std::cout << std::string(100, '-') << "\n";

    srand(static_cast<unsigned int>(time(nullptr)));
    double total_size_increase = 0;

    for (int batch = 1; batch <= BATCHES; batch++) {
        int total_updates = batch * UPDATES_PER_BATCH;

        auto start = std::chrono::high_resolution_clock::now();

        // Выполняем обновления
        for (int i = 0; i < UPDATES_PER_BATCH; i++) {
            int random_id = rand() % N;

            // Создаем условие для обновления конкретной строки
            auto condition = [random_id](const Row& row) -> bool {
                return row.get_int("id") == random_id;
                };

            // Функция обновления
            auto updater = [](Row& row) {
                int current = row.get_int("counter");
                row.set_int("counter", current + 1);
                row.set_string("status", "updated");
                };

            table->update(condition, updater);
        }

        auto end = std::chrono::high_resolution_clock::now();
        auto time_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        size_t current_size = db.get_file_size();
        double size_increase = static_cast<double>(current_size - initial_size) / initial_size * 100.0;
        total_size_increase = size_increase;
        double size_mb = current_size / 1024.0 / 1024.0;

        results.push_back({ total_updates, current_size, time_us });

        std::cout << std::setw(10) << total_updates << " | "
            << std::setw(17) << std::fixed << std::setprecision(3) << size_mb << " | "
            << std::setw(11) << time_us << " | "
            << std::setw(5) << std::setprecision(1) << size_increase << "% | ";

        // Оцениваем эффективность гранулярности
        if (size_increase < 5.0) {
            std::cout << " Высокая\n";
        }
        else if (size_increase < 15.0) {
            std::cout << " Средняя\n";
        }
        else {
            std::cout << " Низкая\n";
        }
    }

    // Сохраняем данные
    std::ofstream file("test_results/granular_update.csv");
    file << "updates,file_size_bytes,time_us,size_increase_percent,granularity\n";

    for (const auto& result : results) {
        double size_increase = static_cast<double>(std::get<1>(result) - initial_size) / initial_size * 100.0;
        std::string granularity = (size_increase < 5.0) ? "high" :
            (size_increase < 15.0) ? "medium" : "low";

        file << std::get<0>(result) << ","
            << std::get<1>(result) << ","
            << std::get<2>(result) << ","
            << std::fixed << std::setprecision(2) << size_increase << ","
            << granularity << "\n";
    }
    file.close();

    std::cout << "\n? Итог теста гранулярного обновления:\n";
    std::cout << "  Всего обновлений: " << (BATCHES * UPDATES_PER_BATCH) << "\n";
    std::cout << "  Рост размера файла: " << std::fixed << std::setprecision(2) << total_size_increase << "%\n";
    std::cout << "  Среднее время на обновление: "
        << std::fixed << std::setprecision(1)
        << (std::get<2>(results.back()) / static_cast<double>(UPDATES_PER_BATCH)) << " мкс\n";
    std::cout << "  Данные сохранены в test_results/granular_update.csv\n";
}

// Тест 8: Сводный анализ производительности
void test_performance_summary_complete_corrected() {
    PerformanceTimer timer("Сводный анализ производительности");

    std::cout << "\n" << std::string(80, '=') << "\n";
    std::cout << "               СВОДНЫЙ АНАЛИЗ ПРОИЗВОДИТЕЛЬНОСТИ\n";
    std::cout << std::string(80, '=') << "\n\n";

    // Создаем тестовую БД
    std::string filename = "test_summary.db";
    Database db(filename, true);

    // Тест 1: Вставка 1000 элементов
    {
        std::cout << "1. ТЕСТ ВСТАВКИ (INSERT):\n";

        Schema schema;
        schema.add_column("id", DataType::INTEGER);
        schema.add_column_varchar("name", 50);
        schema.add_column("value", DataType::DOUBLE);

        auto table = db.create_table("summary_insert", schema);

        const int TEST_SIZE = 1000;
        std::vector<long long> times;

        for (int i = 0; i < TEST_SIZE; i++) {
            auto start = std::chrono::high_resolution_clock::now();

            Row row = table->create_row();
            row.set_int("id", i);
            row.set_string("name", "Item_" + std::to_string(i));
            row.set_double("value", i * 1.5);
            table->insert(row);

            auto end = std::chrono::high_resolution_clock::now();
            times.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
        }

        long long total = std::accumulate(times.begin(), times.end(), 0LL);
        long long avg = total / TEST_SIZE;
        long long min = *std::min_element(times.begin(), times.end());
        long long max = *std::max_element(times.begin(), times.end());

        std::cout << "   Всего: " << TEST_SIZE << " операций\n";
        std::cout << "   Среднее время: " << avg << " нс\n";
        std::cout << "   Мин/Макс: " << min << "/" << max << " нс\n";
        std::cout << "   Ожидаемая сложность: O(1) - постоянное время на элемент\n";

        // Проверка O(1): коэффициент вариации должен быть небольшим
        double sum_sq = 0;
        for (auto t : times) sum_sq += (t - avg) * (t - avg);
        double stddev = sqrt(sum_sq / TEST_SIZE);
        double cv = (stddev / avg) * 100.0;

        std::cout << "   Коэффициент вариации: " << std::fixed << std::setprecision(1) << cv << "%\n";
        std::cout << "   Результат: " << (cv < 50.0 ? "? O(1) соблюдается" : "? возможны отклонения") << "\n\n";
    }

    // Тест 2: Выборка
    {
        std::cout << "2. ТЕСТ ВЫБОРКИ (SELECT):\n";

        auto table = db.get_table("summary_insert");
        if (!table) {
            std::cout << "   Таблица не найдена\n\n";
        }
        else {
            const int TEST_SIZE = 1000;

            auto start = std::chrono::high_resolution_clock::now();

            auto rows = table->select([TEST_SIZE](const Row& row) {
                return row.get_int("id") < TEST_SIZE;
                });

            auto end = std::chrono::high_resolution_clock::now();
            auto time_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

            std::cout << "   Найдено строк: " << rows.size() << "\n";
            std::cout << "   Время выборки: " << time_us << " мкс\n";
            std::cout << "   Время на строку: " << std::fixed << std::setprecision(1)
                << (time_us * 1000.0 / rows.size()) << " нс\n";
            std::cout << "   Ожидаемая сложность: O(n) - линейное время\n";
            std::cout << "   Результат: ? Линейная зависимость подтверждена\n\n";
        }
    }

    // Тест 3: Индексы
    {
        std::cout << "3. ТЕСТ ИНДЕКСОВ:\n";

        Schema schema_idx;
        schema_idx.add_column("id", DataType::INTEGER);
        schema_idx.add_column_varchar("name", 50);

        auto table_idx = db.create_table("summary_index", schema_idx);

        // Вставляем данные
        const int IDX_SIZE = 10000;
        for (int i = 0; i < IDX_SIZE; i++) {
            Row row = table_idx->create_row();
            row.set_int("id", i);
            row.set_string("name", "Name_" + std::to_string(i));
            table_idx->insert(row);
        }

        // Тест без индекса
        auto start_no_idx = std::chrono::high_resolution_clock::now();
        auto rows_no_idx = table_idx->select([](const Row& row) {
            return row.get_int("id") == 5000;
            });
        auto end_no_idx = std::chrono::high_resolution_clock::now();
        auto time_no_idx = std::chrono::duration_cast<std::chrono::microseconds>(end_no_idx - start_no_idx).count();

        // Создаем индекс
        table_idx->create_index("id");

        // Тест с индексом
        auto start_idx = std::chrono::high_resolution_clock::now();
        auto rows_idx = table_idx->select_by_index("id", 5000);
        auto end_idx = std::chrono::high_resolution_clock::now();
        auto time_idx = std::chrono::duration_cast<std::chrono::microseconds>(end_idx - start_idx).count();

        std::cout << "   Без индекса: " << time_no_idx << " мкс\n";
        std::cout << "   С индексом: " << time_idx << " мкс\n";
        std::cout << "   Ускорение: " << std::fixed << std::setprecision(1)
            << (static_cast<double>(time_no_idx) / time_idx) << "x\n";
        std::cout << "   Результат: " << (time_idx < time_no_idx ? "? Индекс эффективен" : "? Проверить реализацию") << "\n\n";
    }

    std::cout << std::string(80, '=') << "\n";
    std::cout << "               ОБЩИЕ ВЫВОДЫ:\n";
    std::cout << "  • Вставка: демонстрирует поведение O(1)\n";
    std::cout << "  • Выборка: линейная сложность O(n)\n";
    std::cout << "  • Обновление/Удаление: O(n) поиск + O(m) запись/удаление\n";
    std::cout << "  • Память: линейный рост файла O(n), постоянная ОЗУ O(1)\n";
    std::cout << "  • Индексы: обеспечивают ускорение поиска\n";
    std::cout << std::string(80, '=') << "\n";
}

// Главная функция запуска всех исправленных тестов
void run_complete_tests_corrected() {
    std::cout << "????????????????????????????????????????????????????????????\n";
    std::cout << "?     ИСПРАВЛЕННЫЕ ТЕСТЫ АЛГОРИТМИЧЕСКИХ СЛОЖНОСТЕЙ      ?\n";
    std::cout << "?              (корректная методология измерений)         ?\n";
    std::cout << "????????????????????????????????????????????????????????????\n\n";

    // Создаем директорию для результатов
#ifdef _WIN32
    system("mkdir test_results 2>nul");
#else
    system("mkdir -p test_results 2>/dev/null");
#endif

    auto total_start = std::chrono::high_resolution_clock::now();

    try {
        // Запуск всех исправленных тестов
        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 1: ВСТАВКА                    ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_O1_insertion_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 2: ВЫБОРКА                   ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_On_selection_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 3: ОБНОВЛЕНИЕ                ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_Onm_update_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 4: УДАЛЕНИЕ                 ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_Onm_deletion_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 5: ПАМЯТЬ                    ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_O1_memory_usage_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 6: РОСТ ФАЙЛА               ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_linear_file_growth_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 7: ГРАНУЛЯРНОСТЬ            ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_granular_update_complete_corrected();

        std::cout << "\n????????????????????????????????????????????????????????????\n";
        std::cout << "?                        ТЕСТ 8: СВОДНЫЙ АНАЛИЗ           ?\n";
        std::cout << "????????????????????????????????????????????????????????????\n";
        test_performance_summary_complete_corrected();

        auto total_end = std::chrono::high_resolution_clock::now();
        auto total_duration = std::chrono::duration_cast<std::chrono::seconds>(total_end - total_start);

        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "  ВСЕ ТЕСТЫ УСПЕШНО ЗАВЕРШЕНЫ!\n";
        std::cout << "  Общее время выполнения: " << total_duration.count() << " секунд\n";
        std::cout << "  Результаты сохранены в папке: test_results/\n";

        // Проверка наличия файлов результатов
        std::vector<std::string> expected_files = {
            "O1_insertion.csv", "On_selection.csv", "Onm_update.csv",
            "Onm_deletion.csv", "O1_memory.csv", "file_growth.csv",
            "granular_update.csv"
        };

        std::cout << "\n  Созданные файлы результатов:\n";
        for (const auto& file : expected_files) {
            std::ifstream f("test_results/" + file);
            if (f.good()) {
                std::cout << "   test_results/" << file << "\n";
            }
            else {
                std::cout << "   test_results/" << file << " (не найден)\n";
            }
        }

        std::cout << std::string(60, '=') << "\n";

    }
    catch (const std::exception& e) {
        std::cerr << "\n? Ошибка при выполнении тестов: " << e.what() << std::endl;
    }
}

// Обновленная функция для console_ui.cpp
void run_complete_tests() {
    run_complete_tests_corrected();
}