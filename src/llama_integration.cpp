#include "llama_integration.h"
#include "sql_adapter.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <chrono>
#include <cstdlib>
#include <windows.h>
#include <algorithm>
#include <unordered_map>
#include <cctype>
#include <iomanip>
#include <windows.h>
#include <tlhelp32.h>

LlamaIntegration::LlamaIntegration(const std::string& custom_model_path)
    : is_initialized(false), is_available(false), using_fallback(false),
    max_tokens(40), temperature(0.1f), context_size(4096) {  // Исправленные значения по умолчанию

    std::cout << "[LLAMA] Initializing Llama integration..." << std::endl;

    if (!custom_model_path.empty()) {
        model_path = custom_model_path;
    }
    else {
        // Используем относительный путь как в рабочем примере
        model_path = "..\\..\\..\\models\\Llama3-2-3B-Instruct-text-to-sql-20K_Q4_K_M.gguf";
    }

    std::cout << "[LLAMA] Model path: " << model_path << std::endl;
    std::cout << "[LLAMA] Default settings: tokens=" << max_tokens
        << ", context=" << context_size
        << ", temp=" << temperature << std::endl;
}

// ИСПРАВЛЕНИЕ ПУТЕЙ WINDOWS 
std::string LlamaIntegration::fix_windows_path(const std::string& path) const {
    std::string fixed = path;

    // 1. Заменяем обратные слэши на прямые (для командной строки)
    std::replace(fixed.begin(), fixed.end(), '\\', '/');

    // 2. Убираем лишние пробелы
    fixed = std::regex_replace(fixed, std::regex("^\\s+|\\s+$"), "");

    // 3. Экранируем кавычки внутри пути (если есть)
    size_t quote_pos = fixed.find('"');
    while (quote_pos != std::string::npos && quote_pos > 0 && quote_pos < fixed.length() - 1) {
        fixed.insert(quote_pos, "\\");
        quote_pos = fixed.find('"', quote_pos + 2);
    }

    // 4. Проверяем, нужно ли добавлять кавычки
    bool needs_quotes = fixed.find(' ') != std::string::npos ||
        fixed.find('&') != std::string::npos ||
        fixed.find('(') != std::string::npos ||
        fixed.find(')') != std::string::npos;

    if (needs_quotes) {
        fixed = "\"" + fixed + "\"";
    }

    return fixed;
}

bool LlamaIntegration::is_valid_path(const std::string& path) const {
    if (path.empty()) return false;

    // Проверяем существование файла
    if (!fs::exists(path)) {
        std::cerr << "[LLAMA] Path does not exist: " << path << std::endl;
        return false;
    }

    // Проверяем, не слишком ли длинный путь
    if (path.length() > 260) {
        std::cerr << "[LLAMA] Path too long: " << path.length() << " chars" << std::endl;
        return false;
    }

    return true;
}

void LlamaIntegration::debug_paths() const {
    std::cout << "\n[LLAMA] === DEBUG PATHS ===" << std::endl;
    std::cout << "[LLAMA] Original llama-cli path: " << llama_cli_path << std::endl;
    std::cout << "[LLAMA] Original model path: " << model_path << std::endl;

    std::string fixed_cli = fix_windows_path(llama_cli_path);
    std::string fixed_model = fix_windows_path(model_path);

    std::cout << "[LLAMA] Fixed llama-cli path: " << fixed_cli << std::endl;
    std::cout << "[LLAMA] Fixed model path: " << fixed_model << std::endl;

    std::cout << "[LLAMA] Llama-cli exists: " << (fs::exists(llama_cli_path) ? "YES" : "NO") << std::endl;
    std::cout << "[LLAMA] Model exists: " << (fs::exists(model_path) ? "YES" : "NO") << std::endl;
    std::cout << "[LLAMA] ====================\n" << std::endl;
}
// ===============================================

bool LlamaIntegration::find_llama_cli() {
    std::string llama_cli_dir = "C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\build\\bin\\Release";
    std::string full_path = llama_cli_dir + "\\llama-cli.exe";

    // Проверяем существование файла
    if (fs::exists(full_path)) {
        llama_cli_path = full_path;
        std::cout << "[LLAMA] ? Found llama-cli: " << llama_cli_path << std::endl;

        // Проверяем размер файла
        try {
            auto size = fs::file_size(full_path);
            std::cout << "[LLAMA] File size: " << (size / 1024 / 1024) << " MB" << std::endl;
        }
        catch (...) {
            std::cout << "[LLAMA] Could not get file size" << std::endl;
        }

        return true;
    }

    // Ищем альтернативные пути
    std::vector<std::string> alternative_paths = {
        "C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\build\\bin\\Debug\\llama-cli.exe",
        "C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\build\\Release\\bin\\llama-cli.exe",
        "llama-cli.exe",
        ".\\llama-cli.exe"
    };

    for (const auto& path : alternative_paths) {
        if (fs::exists(path)) {
            llama_cli_path = fs::absolute(path).string();
            std::cout << "[LLAMA] ? Found llama-cli (alternative): " << llama_cli_path << std::endl;
            return true;
        }
    }

    std::cout << "[LLAMA] ? llama-cli not found at: " << full_path << std::endl;
    std::cout << "[LLAMA] Current directory: " << fs::current_path().string() << std::endl;
    return false;
}
bool LlamaIntegration::check_model() const {
    // Проверяем модель по относительному пути от llama-cli
    std::string model_full_path = "C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\models\\Llama3-2-3B-Instruct-text-to-sql-20K_Q4_K_M.gguf";

    bool exists = fs::exists(model_full_path);
    if (exists) {
        try {
            auto size = fs::file_size(model_full_path);
            std::cout << "[LLAMA] ? Model found, size: " << (size / (1024 * 1024)) << " MB" << std::endl;
        }
        catch (...) {
            // Игнорируем ошибки получения размера
        }
    }
    else {
        std::cout << "[LLAMA] ? Model not found at: " << model_full_path << std::endl;
    }
    return exists;
}

bool LlamaIntegration::initialize() {
    if (is_initialized) {
        std::cout << "[LLAMA] Already initialized" << std::endl;
        return is_available;
    }

    std::cout << "\n[LLAMA] === INITIALIZATION START ===" << std::endl;
    std::cout << "[LLAMA] Looking for llama-cli and model..." << std::endl;

    // Проверяем существование llama-cli
    bool found_cli = find_llama_cli();
    std::cout << "[LLAMA] llama-cli found: " << (found_cli ? "YES" : "NO") << std::endl;

    if (found_cli) {
        std::cout << "[LLAMA] llama-cli path: " << llama_cli_path << std::endl;
        std::cout << "[LLAMA] File exists: " << (fs::exists(llama_cli_path) ? "YES" : "NO") << std::endl;
    }

    // Проверяем модель
    bool found_model = check_model();
    std::cout << "[LLAMA] Model found: " << (found_model ? "YES" : "NO") << std::endl;

    if (!found_cli || !found_model) {
        std::cout << "[LLAMA] !!! CRITICAL: Missing components" << std::endl;
        std::cout << "[LLAMA] Switching to FALLBACK mode" << std::endl;

        is_initialized = true;
        is_available = false;
        using_fallback = true;

        std::cout << "[LLAMA] === INITIALIZATION END (FALLBACK) ===" << std::endl;
        return false;
    }

    // Проверка памяти
    check_system_memory();

    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    // Если меньше 1GB свободно, fallback
   /* if (memInfo.ullAvailPhys < 1LL * 1024 * 1024 * 1024) {
        std::cout << "[LLAMA] !!! Low memory detected: "
            << (memInfo.ullAvailPhys / (1024 * 1024 * 1024))
            << " GB available" << std::endl;
        std::cout << "[LLAMA] Switching to FALLBACK mode" << std::endl;

        is_initialized = true;
        is_available = false;
        using_fallback = true;

        std::cout << "[LLAMA] === INITIALIZATION END (FALLBACK - LOW MEM) ===" << std::endl;
        return false;
    }*/

    // Настройки
    max_tokens = 40;
    context_size = 4096;
    temperature = 0.1f;

    // Пробуем быстрый тест
    std::cout << "[LLAMA] Trying quick test..." << std::endl;

    // Создаем простой тестовый промпт
    std::string test_prompt = "Convert to SQL: 'show users'\nOutput: ";

    // Сохраняем в файл
    std::ofstream test_file("test_llama_prompt.txt");
    if (test_file) {
        test_file << test_prompt;
        test_file.close();
    }

    // Формируем тестовую команду
    std::string test_command =
        "\"" + llama_cli_path + "\" "
        "-m \"" + model_path + "\" "
        "-f test_llama_prompt.txt "
        "-n 5 "  // Только 5 токенов для теста
        "--ctx-size 512 "
        "--temp 0.0 "
        "--log-disable "
        "--no-display-prompt ";

    std::cout << "[LLAMA] Test command: " << test_command << std::endl;

    // Запускаем тест
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // Создаем pipe
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;

    HANDLE hReadPipe, hWritePipe;
    if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0)) {
        std::cout << "[LLAMA] Failed to create pipe" << std::endl;
        using_fallback = true;
    }
    else {
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);

        si.hStdError = hWritePipe;
        si.hStdOutput = hWritePipe;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;

        char* cmd_line = _strdup(test_command.c_str());

        BOOL success = CreateProcessA(
            NULL, cmd_line, NULL, NULL, TRUE,
            CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP,
            NULL, NULL, &si, &pi
        );

        free(cmd_line);

        if (success) {
            CloseHandle(hWritePipe);

            // Ждем максимум 10 секунд
            WaitForSingleObject(pi.hProcess, 10000);

            // Читаем вывод
            char buffer[1024];
            DWORD bytesRead;
            std::string test_output;

            while (ReadFile(hReadPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
                buffer[bytesRead] = '\0';
                test_output += buffer;
            }

            CloseHandle(hReadPipe);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);

            std::cout << "[LLAMA] Test output length: " << test_output.length() << std::endl;

            /*if (!test_output.empty()) {
                std::cout << "[LLAMA] Test output: " << test_output.substr(0, std::min<size_t>(100, test_output.length()))
                    << (test_output.length() > 100 ? "..." : "") << std::endl;

                if (test_output.find("SELECT") != std::string::npos ||
                    test_output.find("select") != std::string::npos) {
                    std::cout << "[LLAMA] !!! TEST SUCCESSFUL - Neural network works!" << std::endl;
                    is_available = true;
                    using_fallback = false;
                }
                else {
                    std::cout << "[LLAMA] !!! Test failed - no SQL in output" << std::endl;
                    using_fallback = true;
                }
            }
            else {
                std::cout << "[LLAMA] !!! Test failed - empty output" << std::endl;
                using_fallback = true;
            }*/
        }
        else {
            std::cout << "[LLAMA] !!! Failed to start test process" << std::endl;
            using_fallback = true;
            CloseHandle(hReadPipe);
            CloseHandle(hWritePipe);
        }

        // Удаляем тестовый файл
        fs::remove("test_llama_prompt.txt");
    }

    is_initialized = true;

    if (using_fallback) {
        is_available = false;
        std::cout << "[LLAMA] === INITIALIZATION END (FALLBACK AFTER TEST) ===" << std::endl;
    }
    else {
        is_available = true;
        std::cout << "[LLAMA] === INITIALIZATION END (NEURAL NETWORK READY) ===" << std::endl;
    }

    return !using_fallback;
}

std::string LlamaIntegration::create_sql_prompt(const std::string& natural_language) const {
    std::ostringstream prompt;

    prompt << "Convert natural language to SQL. Use this exact database schema:\n\n";

    prompt << "Tables and columns:\n\n";

    prompt << "1. users table:\n";
    prompt << "   - user_id INTEGER\n";
    prompt << "   - name VARCHAR\n";
    prompt << "   - email VARCHAR\n";
    prompt << "   - isverified BOOLEAN\n";
    prompt << "   - avatar VARCHAR\n";
    prompt << "   - password_hash VARCHAR\n";
    prompt << "   - isadmin BOOLEAN\n";
    prompt << "   - github_id VARCHAR\n";
    prompt << "   - role VARCHAR\n";
    prompt << "   - reg_date VARCHAR\n\n";

    prompt << "2. news table:\n";
    prompt << "   - new_id INTEGER\n";
    prompt << "   - header VARCHAR\n";
    prompt << "   - cover VARCHAR\n";
    prompt << "   - id_author INTEGER (references users.user_id)\n";
    prompt << "   - content VARCHAR\n";
    prompt << "   - pub_date VARCHAR\n\n";

    prompt << "3. comments table:\n";
    prompt << "   - comment_id INTEGER\n";
    prompt << "   - text VARCHAR\n";
    prompt << "   - id_new INTEGER (references news.new_id)\n";
    prompt << "   - id_author INTEGER (references users.user_id)\n";
    prompt << "   - pub_date VARCHAR\n\n";

    prompt << "Rules:\n";
    prompt << "1. Output ONLY SQL query\n";
    prompt << "2. End with semicolon ;\n";
    prompt << "3. Use 'single quotes' for strings\n";
    prompt << "4. Use true/false for booleans\n";
    prompt << "5. Date format: 'YYYY-MM-DD'\n";
    prompt << "6. Use JOINs when querying multiple tables\n\n";

    prompt << "Examples:\n";
    prompt << "Input: \"show all users\"\n";
    prompt << "Output: SELECT * FROM users;\n\n";

    prompt << "Input: \"show admin users\"\n";
    prompt << "Output: SELECT * FROM users WHERE isadmin = true;\n\n";

    prompt << "Input: \"show news by author 1\"\n";
    prompt << "Output: SELECT * FROM news WHERE id_author = 1;\n\n";

    prompt << "Input: \"show comments for news 1\"\n";
    prompt << "Output: SELECT * FROM comments WHERE id_new = 1;\n\n";

    prompt << "Input: \"count users\"\n";
    prompt << "Output: SELECT COUNT(*) FROM users;\n\n";

    prompt << "Now convert this:\n";
    prompt << "Input: \"" << natural_language << "\"\n";
    prompt << "Output: ";

    return prompt.str();
}

// В llama_integration.cpp замените функцию execute_llama_cli на эту версию:

std::string LlamaIntegration::execute_llama_cli(const std::string& prompt) const {
    if (!is_available) {
        return "";
    }

    // Пути
    std::string llama_cli_dir = "C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\build\\bin\\Release";
    std::string llama_exe = "llama-cli.exe";
    std::string full_model_path = "C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\models\\tinyllama-1.1b-chat-v1.0.Q4_K_M.gguf";

    // Проверяем существование файлов
    std::string full_llama_exe = llama_cli_dir + "\\" + llama_exe;
    if (!fs::exists(full_llama_exe)) {
        std::cerr << "[LLAMA] llama-cli.exe not found at: " << full_llama_exe << std::endl;
        return "";
    }

    if (!fs::exists(full_model_path)) {
        std::cerr << "[LLAMA] Model not found at: " << full_model_path << std::endl;
        return "";
    }

    // СОЗДАЕМ ФАЙЛ В ДИРЕКТОРИИ llama_cli_dir
    std::string temp_file = llama_cli_dir + "\\temp_prompt.txt";
    std::ofstream prompt_file(temp_file);
    if (!prompt_file) {
        std::cerr << "[LLAMA] Cannot create prompt file at: " << temp_file << std::endl;
        return "";
    }

    // Пишем УПРОЩЕННЫЙ промпт
    prompt_file << prompt;
    prompt_file << "Output only SQL ending with semicolon.\n";
    prompt_file << "SQL: ";
    prompt_file << "/exit\n";
    prompt_file.close();

    std::cout << "[LLAMA] Created prompt file: " << temp_file << std::endl;
    std::cout << "[LLAMA] File exists: " << (fs::exists(temp_file) ? "YES" : "NO") << std::endl;

    if (fs::exists(temp_file)) {
        try {
            auto size = fs::file_size(temp_file);
            std::cout << "[LLAMA] File size: " << size << " bytes" << std::endl;
        }
        catch (...) {
            std::cout << "[LLAMA] Cannot get file size" << std::endl;
        }
    }

    // Формируем командную строку с использованием файла
    std::string command_line =
        "cd /d \"" + llama_cli_dir + "\" && " +
        "\"" + llama_exe + "\" " +
        "-m \"" + full_model_path + "\" " +
        "-f \"temp_prompt.txt\" " +  // Относительный путь, так как мы уже в директории
        "-n " + std::to_string(max_tokens) + " " +
        "--ctx-size " + std::to_string(context_size) + " " +
        "--temp 0.1 " +  // Используем точку, а не запятую
        "--log-disable " +
        "--no-display-prompt";

    std::cout << "[LLAMA] Command line: " << command_line << std::endl;

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // Создаем pipe для чтения вывода
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;

    HANDLE hReadPipe, hWritePipe;
    if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0)) {
        std::cerr << "[LLAMA] CreatePipe failed" << std::endl;
        fs::remove(temp_file);  // Удаляем временный файл
        return "";
    }

    si.hStdOutput = hWritePipe;
    si.hStdError = hWritePipe;
    si.hStdInput = INVALID_HANDLE_VALUE;  // Не даем stdin
    si.dwFlags |= STARTF_USESTDHANDLES;
    si.wShowWindow = SW_HIDE;  // Скрываем окно

    // Создаем процесс
    std::string cmd = "cmd.exe /c \"" + command_line + "\"";
    std::vector<char> cmd_line(cmd.begin(), cmd.end());
    cmd_line.push_back('\0');

    auto start_time = std::chrono::high_resolution_clock::now();

    // Создаем процесс
    BOOL success = CreateProcessA(
        NULL,
        cmd_line.data(),
        NULL,
        NULL,
        TRUE,
        CREATE_NO_WINDOW,
        NULL,
        NULL,
        &si,
        &pi
    );

    if (!success) {
        DWORD error = GetLastError();
        std::cerr << "[LLAMA] CreateProcess failed, error: " << error << std::endl;
        CloseHandle(hReadPipe);
        CloseHandle(hWritePipe);
        fs::remove(temp_file);
        return "";
    }

    CloseHandle(hWritePipe);

    // Читаем вывод из pipe
    std::string result;
    char buffer[4096];
    DWORD bytesRead;

    // Ждем завершения процесса
    DWORD waitResult = WaitForSingleObject(pi.hProcess, 30000);

    if (waitResult == WAIT_TIMEOUT) {
        std::cerr << "[LLAMA] Process timeout (30 seconds)" << std::endl;
        TerminateProcess(pi.hProcess, 1);
    }

    // Читаем весь доступный вывод
    while (true) {
        if (!ReadFile(hReadPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
            break;
        }

        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            result += buffer;
        }
        else {
            break;
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    std::cout << "[LLAMA] Process completed in " << duration.count() << " ms" << std::endl;

    // Закрываем дескрипторы
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hReadPipe);

    // Удаляем временный файл
    try {
        fs::remove(temp_file);
        std::cout << "[LLAMA] Temporary file removed" << std::endl;
    }
    catch (...) {
        std::cout << "[LLAMA] Could not remove temporary file" << std::endl;
    }

    // Выводим отладочную информацию
    std::cout << "[LLAMA] Raw response length: " << result.length() << " chars" << std::endl;

    if (!result.empty()) {
        std::cout << "[LLAMA] Full response:\n" << result << std::endl;
    }

    return result;
}



// Вспомогательная функция для экранирования строк в командной строке
std::string LlamaIntegration::escape_string_for_cmd(const std::string& input) const {
    std::string escaped = input;

    // Экранируем кавычки
    size_t pos = 0;
    while ((pos = escaped.find('\"', pos)) != std::string::npos) {
        escaped.replace(pos, 1, "\\\"");
        pos += 2;
    }

    // Экранируем обратные слэши перед кавычками
    pos = 0;
    while ((pos = escaped.find('\\', pos)) != std::string::npos) {
        if (pos + 1 < escaped.length() && escaped[pos + 1] == '\"') {
            escaped.insert(pos, "\\");
            pos += 2;
        }
        else {
            pos++;
        }
    }

    return escaped;
}
std::string LlamaIntegration::extract_sql_from_response(const std::string& response) const {
    if (response.empty()) {
        std::cout << "[LLAMA] ? Empty response, cannot extract SQL" << std::endl;
        return "";
    }

    std::cout << "[LLAMA] Trying to extract SQL from " << response.length() << " chars" << std::endl;

    // Ищем последние осмысленные строки (после прогресс-бара)
    std::istringstream stream(response);
    std::string line;
    std::vector<std::string> all_lines;

    while (std::getline(stream, line)) {
        all_lines.push_back(line);
    }

    std::cout << "[LLAMA] Total lines in response: " << all_lines.size() << std::endl;

    // Идем с конца, чтобы найти последние содержательные строки
    std::vector<std::string> meaningful_lines;
    bool found_content = false;

    for (int i = all_lines.size() - 1; i >= 0; i--) {
        std::string current_line = all_lines[i];

        // Убираем пробелы
        current_line = std::regex_replace(current_line, std::regex("^\\s+|\\s+$"), "");

        if (current_line.empty()) {
            continue;  // Пропускаем пустые строки
        }

        // Если нашли что-то похожее на SQL или английский текст
        if (current_line.find("SELECT") != std::string::npos ||
            current_line.find("select") != std::string::npos ||
            current_line.find("INSERT") != std::string::npos ||
            current_line.find("insert") != std::string::npos ||
            current_line.find("CREATE") != std::string::npos ||
            current_line.find("create") != std::string::npos ||
            current_line.find("FROM") != std::string::npos ||
            current_line.find("from") != std::string::npos ||
            current_line.find("WHERE") != std::string::npos ||
            current_line.find("where") != std::string::npos ||
            (current_line.find(';') != std::string::npos && current_line.length() > 5)) {

            found_content = true;
            meaningful_lines.insert(meaningful_lines.begin(), current_line);
        }
        else if (found_content && current_line.length() > 2) {
            // Добавляем контекстные строки после того как нашли SQL
            meaningful_lines.insert(meaningful_lines.begin(), current_line);
        }
    }

    // Если не нашли SQL, берем последние 10 строк
    if (meaningful_lines.empty()) {
        std::cout << "[LLAMA] No SQL found, taking last 10 lines" << std::endl;
        int start_idx = std::max<int>(0, all_lines.size() - 10);
        for (int i = start_idx; i < all_lines.size(); i++) {
            std::string cleaned = all_lines[i];
            cleaned = std::regex_replace(cleaned, std::regex("^\\s+|\\s+$"), "");
            if (!cleaned.empty() && cleaned.length() > 2) {
                meaningful_lines.push_back(cleaned);
            }
        }
    }

    std::cout << "[LLAMA] Found " << meaningful_lines.size() << " meaningful lines" << std::endl;

    // Показываем найденные строки
    for (size_t i = 0; i < meaningful_lines.size(); i++) {
        std::cout << "[LLAMA] [" << i << "] " << meaningful_lines[i] << std::endl;
    }

    // Пробуем найти SQL в найденных строках
    for (const auto& line : meaningful_lines) {
        std::string upper = line;
        std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

        // Ищем SQL команды
        if (upper.find("SELECT ") == 0 ||
            upper.find("INSERT ") == 0 ||
            upper.find("UPDATE ") == 0 ||
            upper.find("DELETE ") == 0 ||
            upper.find("CREATE ") == 0 ||
            upper.find("DROP ") == 0 ||
            upper.find("ALTER ") == 0) {

            std::string sql = line;

            // Добавляем точку с запятой если нужно
            if (sql.find(';') == std::string::npos) {
                sql += ";";
            }

            // Очищаем
            sql = std::regex_replace(sql, std::regex("\\s+"), " ");
            sql = std::regex_replace(sql, std::regex("^\\s+|\\s+$"), "");

            if (sql.length() > 5) {
                std::cout << "[LLAMA] ? Extracted SQL (direct match): " << sql << std::endl;
                return sql;
            }
        }
    }

    // Ищем SQL в середине строк
    for (const auto& line : meaningful_lines) {
        std::string line_upper = line;
        std::transform(line_upper.begin(), line_upper.end(), line_upper.begin(), ::toupper);

        // Ищем ключевые слова SQL
        if (line_upper.find(" SELECT ") != std::string::npos ||
            line_upper.find(" FROM ") != std::string::npos ||
            line_upper.find(" WHERE ") != std::string::npos ||
            line_upper.find(" INSERT ") != std::string::npos ||
            line_upper.find(" CREATE ") != std::string::npos) {

            // Извлекаем SQL из строки
            std::string sql = line;

            // Находим начало SQL (первое ключевое слово)
            std::string lower_line = line;
            std::transform(lower_line.begin(), lower_line.end(), lower_line.begin(), ::tolower);

            size_t sql_start = std::string::npos;
            const std::vector<std::string> keywords = { "select", "insert", "update", "delete", "create", "drop", "alter" };

            for (const auto& keyword : keywords) {
                size_t pos = lower_line.find(keyword);
                if (pos != std::string::npos && (sql_start == std::string::npos || pos < sql_start)) {
                    sql_start = pos;
                }
            }

            if (sql_start != std::string::npos) {
                sql = sql.substr(sql_start);

                // Добавляем точку с запятой если нужно
                if (sql.find(';') == std::string::npos) {
                    sql += ";";
                }

                // Обрезаем до точки с запятой
                size_t semicolon = sql.find(';');
                if (semicolon != std::string::npos) {
                    sql = sql.substr(0, semicolon + 1);
                }

                sql = std::regex_replace(sql, std::regex("\\s+"), " ");
                sql = std::regex_replace(sql, std::regex("^\\s+|\\s+$"), "");

                if (sql.length() > 5) {
                    std::cout << "[LLAMA] ? Extracted SQL (keyword search): " << sql << std::endl;
                    return sql;
                }
            }
        }
    }

    // Если нашли только одну осмысленную строку, используем ее
    if (meaningful_lines.size() == 1) {
        std::string sql = meaningful_lines[0];
        if (sql.find(';') == std::string::npos) {
            sql += ";";
        }
        sql = std::regex_replace(sql, std::regex("\\s+"), " ");
        sql = std::regex_replace(sql, std::regex("^\\s+|\\s+$"), "");

        if (sql.length() > 10) {
            std::cout << "[LLAMA] ? Using single meaningful line as SQL: " << sql << std::endl;
            return sql;
        }
    }

    // Если ничего не нашли, покажем последние 20 строк для отладки
    std::cout << "[LLAMA] ? Could not extract SQL. Last 20 lines of raw response:" << std::endl;
    int start_idx = std::max<int>(0, all_lines.size() - 20);
    for (int i = start_idx; i < all_lines.size(); i++) {
        std::cout << "  [" << i << "] " << all_lines[i] << std::endl;
    }

    return "";
}

std::string LlamaIntegration::process_with_fallback(const std::string& query) {
    std::string lower = query;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // Определяем таблицу
    std::string target_table = "news";

    if (lower.find("comment") != std::string::npos) {
        target_table = "comments";
    }
    else if (lower.find("user") != std::string::npos) {
        target_table = "users";
    }

    // Определяем тип запроса
    if (lower.find("select") != std::string::npos ||
        lower.find("show") != std::string::npos ||
        lower.find("find") != std::string::npos ||
        lower.find("display") != std::string::npos ||
        lower.find("get") != std::string::npos) {

        // Проверяем условия WHERE
        if (lower.find("where") != std::string::npos) {
            if (lower.find("id") != std::string::npos) {
                if (target_table == "comments") {
                    return "SELECT * FROM comments WHERE comment_id = 1;";
                }
                else if (target_table == "news") {
                    return "SELECT * FROM news WHERE new_id = 1;";
                }
                else if (target_table == "users") {
                    return "SELECT * FROM users WHERE id = 1;";
                }
            }
            if (lower.find("author") != std::string::npos) {
                return "SELECT * FROM " + target_table + " WHERE id_author = 1;";
            }
        }

        if (lower.find("count") != std::string::npos ||
            lower.find("how many") != std::string::npos) {
            return "SELECT COUNT(*) FROM " + target_table + ";";
        }

        return "SELECT * FROM " + target_table + ";";
    }
    else if (lower.find("create") != std::string::npos && lower.find("table") != std::string::npos) {
        // Обработка CREATE TABLE
        if (lower.find("user") != std::string::npos) {
            return "CREATE TABLE users (id INT, name VARCHAR(50), age INT, email VARCHAR(100), city VARCHAR(50), created_at DATE);";
        }
        else if (lower.find("comment") != std::string::npos) {
            return "CREATE TABLE comments (comment_id INT, text TEXT, id_new INT, id_author INT, pub_date DATE);";
        }
        else if (lower.find("news") != std::string::npos) {
            return "CREATE TABLE news (new_id INT, header VARCHAR(200), cover VARCHAR(100), id_author INT, content TEXT, pub_date DATE);";
        }
        else {
            return "CREATE TABLE " + target_table + " (id INT, name VARCHAR(50));";
        }
    }
    else if (lower.find("count") != std::string::npos ||
        lower.find("how many") != std::string::npos) {
        return "SELECT COUNT(*) FROM " + target_table + ";";
    }
    else if (lower.find("insert") != std::string::npos ||
        lower.find("add") != std::string::npos) {
        return "INSERT INTO " + target_table + " (id, name) VALUES (1, 'Test');";
    }

    return "SELECT * FROM " + target_table + " LIMIT 5;";
}

std::string LlamaIntegration::natural_language_to_sql(const std::string& natural_language) {
    if (!is_initialized) {
        initialize();
    }

    if (natural_language.empty()) {
        return "SELECT 'Empty query' as error;";
    }

    std::cout << "[LLAMA] Processing: \"" << natural_language << "\"" << std::endl;

    if (using_fallback) {
        std::cout << "[LLAMA] ?? Using FALLBACK mode (pattern matching)" << std::endl;
        return process_with_fallback(natural_language);
    }

    // Первый реальный тест нейросети происходит здесь
    std::cout << "[LLAMA] ?? First attempt with neural network..." << std::endl;
    auto start_time = std::chrono::high_resolution_clock::now();

    std::string prompt = create_sql_prompt(natural_language);
    std::string raw_response = execute_llama_cli(prompt);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    std::cout << "[LLAMA] Neural network time: " << duration.count() << " ms" << std::endl;

    // Сохраняем сырой вывод в файл для отладки
    if (!raw_response.empty()) {
        std::ofstream debug_file("llama_debug_output.txt");
        if (debug_file) {
            debug_file << raw_response;
            debug_file.close();
            std::cout << "[LLAMA] Raw response saved to llama_debug_output.txt" << std::endl;
        }
    }

    if (raw_response.empty()) {
        std::cout << "[LLAMA] ? Neural network failed (no response), switching to fallback" << std::endl;
        using_fallback = true;
        return process_with_fallback(natural_language);
    }

    std::string sql = extract_sql_from_response(raw_response);

    if (!sql.empty()) {
        std::cout << "[LLAMA] ? Neural network SUCCESS!" << std::endl;
        return sql;
    }
    else {
        std::cout << "[LLAMA] ? Could not extract SQL from response, using fallback" << std::endl;
        using_fallback = true;
        return process_with_fallback(natural_language);
    }
}

std::string LlamaIntegration::get_status() const {
    std::ostringstream status;

    status << "[LLAMA] === STATUS ===\n";

    if (using_fallback) {
        status << "[LLAMA] Mode: ?? FALLBACK (pattern matching)\n";
    }
    else if (is_available) {
        status << "[LLAMA] Mode: ?? NEURAL NETWORK\n";
    }
    else {
        status << "[LLAMA] Mode: ? NOT AVAILABLE\n";
    }

    status << "[LLAMA] Initialized: " << (is_initialized ? "YES" : "NO") << "\n";

    if (is_initialized) {
        status << "[LLAMA] Model: " << (check_model() ? "? FOUND" : "? NOT FOUND") << "\n";
        status << "[LLAMA] Llama-cli: " << (llama_cli_path.empty() ? "? NOT FOUND" : "? FOUND") << "\n";

        if (!using_fallback) {
            status << "[LLAMA] Max tokens: " << max_tokens << "\n";
            status << "[LLAMA] Context size: " << context_size << "\n";
            status << "[LLAMA] Temperature: " << temperature << "\n";
        }
    }

    return status.str();
}

void LlamaIntegration::benchmark_test(int iterations) {
    if (using_fallback) {
        std::cout << "[LLAMA] Cannot benchmark in fallback mode" << std::endl;
        return;
    }

    if (!is_available) {
        std::cout << "[LLAMA] Neural network not available for benchmark" << std::endl;
        return;
    }

    std::cout << "[LLAMA] Starting benchmark..." << std::endl;

    std::vector<std::string> test_queries = {
        "Show all comments",
        "news where id 2",
        "count comments",
        "find users from London",
        "create table users with id and name"
    };

    for (int i = 0; i < iterations; i++) {
        std::cout << "\n--- Iteration " << (i + 1) << " ---" << std::endl;

        for (const auto& query : test_queries) {
            auto start = std::chrono::high_resolution_clock::now();
            std::string sql = natural_language_to_sql(query);
            auto end = std::chrono::high_resolution_clock::now();

            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

            std::cout << "[LLAMA] \"" << query << "\" -> " << sql
                << " (" << duration.count() << " ms)" << std::endl;
        }
    }

    std::cout << "\n[LLAMA] Benchmark complete" << std::endl;
}

void LlamaIntegration::check_system_memory() const {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    std::cout << "[LLAMA] System Memory:" << std::endl;
    std::cout << "[LLAMA]   Total: " << (memInfo.ullTotalPhys / (1024 * 1024 * 1024)) << " GB" << std::endl;
    std::cout << "[LLAMA]   Available: " << (memInfo.ullAvailPhys / (1024 * 1024 * 1024)) << " GB" << std::endl;
    std::cout << "[LLAMA]   Usage: " << memInfo.dwMemoryLoad << "%" << std::endl;
}

bool LlamaIntegration::test_connection() {
    std::cout << "[LLAMA] Testing connection with simple query..." << std::endl;

    std::string test_query = "show all users";
    std::string sql = natural_language_to_sql(test_query);

    if (!sql.empty() && sql.find("SELECT") != std::string::npos) {
        std::cout << "[LLAMA] ? Connection test successful" << std::endl;
        return true;
    }

    std::cout << "[LLAMA] ? Connection test failed" << std::endl;
    return false;
}