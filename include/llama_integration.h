#ifndef LLAMA_INTEGRATION_H
#define LLAMA_INTEGRATION_H

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <filesystem>

namespace fs = std::filesystem;

class LlamaIntegration {
private:
    // Пути
    std::string model_path;
    std::string llama_cli_path;

    // Состояние
    bool is_initialized;
    bool is_available;
    bool using_fallback;

    // Настройки генерации
    int max_tokens;
    float temperature;
    int context_size;

    // Поиск llama-cli.exe
    bool find_llama_cli();

    // Проверка модели
    bool check_model() const;

    // Создание промпта
    std::string create_sql_prompt(const std::string& natural_language) const;

    std::string escape_string_for_cmd(const std::string& input) const;
    // Очистка ответа
    std::string extract_sql_from_response(const std::string& response) const;

    // Запуск llama-cli (ИСПРАВЛЕННЫЙ)
    std::string execute_llama_cli(const std::string& prompt) const;

    // Fallback функция
    std::string process_with_fallback(const std::string& query);

    // Вспомогательные функции для исправления путей
    std::string fix_windows_path(const std::string& path) const;
    bool is_valid_path(const std::string& path) const;

public:
    LlamaIntegration(const std::string& custom_model_path = "");
    ~LlamaIntegration() = default;

    // Инициализация
    bool initialize();

    // Основная функция
    std::string natural_language_to_sql(const std::string& natural_language);

    // Проверка доступности
    bool is_ready() const { return is_initialized && is_available; }
    bool is_fallback_mode() const { return using_fallback; }

    // Геттеры
    std::string get_model_path() const { return model_path; }
    std::string get_cli_path() const { return llama_cli_path; }
    std::string get_status() const;

    // Настройка параметров
    void set_max_tokens(int tokens) { max_tokens = tokens; }
    void set_temperature(float temp) { temperature = temp; }
    void set_context_size(int size) { context_size = size; }

    // Тестирование
    bool test_connection();
    void benchmark_test(int iterations = 3);

    // Проверка памяти
    void check_system_memory() const;

    // Отладка (новая функция)
    void debug_paths() const;
};

#endif // LLAMA_INTEGRATION_H