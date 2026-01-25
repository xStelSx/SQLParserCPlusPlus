#include "console_ui.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <fstream>
#include <chrono>
#include <regex>
#include <algorithm>
#include <cctype>
#include <windows.h>
#include <tlhelp32.h>

ConsoleUI::ConsoleUI() : db(nullptr), sql_adapter(nullptr),
interactive_mode(true), llama_available(false) {

    // Инициализируем Llama интеграцию (без теста)
    initialize_llama();
}

void ConsoleUI::initialize_llama() {
    try {
        std::cout << "[SYSTEM] Initializing Llama NLP integration..." << std::endl;

        // Создаем интеграцию
        llama_integration = std::make_unique<LlamaIntegration>();

        // Инициализируем БЕЗ теста соединения
        if (llama_integration->initialize()) {
            // Проверяем режим работы
            if (llama_integration->is_ready() && !llama_integration->is_fallback_mode()) {
                llama_available = true;
                std::cout << "[SYSTEM]  NLP: NEURAL NETWORK READY" << std::endl;
            }
            else {
                llama_available = true;  // Fallback все равно доступен
                std::cout << "[SYSTEM]   NLP: FALLBACK MODE" << std::endl;
            }
        }
        else {
            std::cout << "[SYSTEM]  NLP: INITIALIZATION FAILED" << std::endl;
            llama_available = false;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[SYSTEM]  Llama initialization error: " << e.what() << std::endl;
        llama_available = false;
    }
}

void ConsoleUI::run() {
    show_welcome();

    bool running = true;
    std::string command;

    while (running) {
        show_menu();

        std::cout << "> ";
        if (!std::getline(std::cin, command)) {
            break;
        }

        command = SQLAdapter::trim(command);

        if (command.empty()) {
            continue;
        }

        handle_command(command);
    }
}

void ConsoleUI::show_menu() {
    std::cout << "\n" << std::string(40, '=') << std::endl;
    std::cout << "     LLP DATABASE SYSTEM" << std::endl;
    std::cout << std::string(40, '=') << std::endl;

    if (db) {
        std::cout << "Database: " << current_db_path << std::endl;
    }
    else {
        std::cout << "No database opened" << std::endl;
    }

    if (llama_integration) {
        if (llama_integration->is_fallback_mode()) {
            std::cout << "NLP:    FALLBACK MODE" << std::endl;
        }
        else if (llama_integration->is_ready()) {
            std::cout << "NLP:   NEURAL NETWORK" << std::endl;
        }
        else {
            std::cout << "NLP:   NOT AVAILABLE" << std::endl;
        }
    }

    std::cout << std::string(40, '-') << std::endl;
    std::cout << "1. create_db  - Create new database" << std::endl;
    std::cout << "2. open_db    - Open existing database" << std::endl;
    std::cout << "3. sql        - SQL command mode" << std::endl;
    std::cout << "4. test       - Run performance tests" << std::endl;
    std::cout << "5. nlp        - Natural Language mode" << std::endl;
    //std::cout << "6. status     - Show system status" << std::endl;
    //std::cout << "7. benchmark  - Benchmark NLP" << std::endl;
    std::cout << "0. exit       - Exit program" << std::endl;
    std::cout << std::string(40, '=') << std::endl;
}

void ConsoleUI::handle_command(const std::string& command) {
    std::vector<std::string> tokens = SQLAdapter::split(command, ' ');
    if (tokens.empty()) return;

    std::string cmd = SQLAdapter::trim(tokens[0]);
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

    if (cmd == "1" || cmd == "create_db") {
        create_database();
    }
    else if (cmd == "2" || cmd == "open_db") {
        open_database();
    }
    else if (cmd == "3" || cmd == "sql") {
        run_sql_mode();
    }
    else if (cmd == "4" || cmd == "test") {
        run_test_mode();
    }
    else if (cmd == "5" || cmd == "nlp") {
        run_nlp_mode();
    }
    else if (cmd == "6" || cmd == "status") {
        show_status();
    }
    else if (cmd == "7" || cmd == "benchmark") {
        if (llama_integration) {
            llama_integration->benchmark_test(2);
        }
        else {
            std::cout << "NLP not initialized" << std::endl;
        }
    }
    else if (cmd == "0" || cmd == "exit" || cmd == "quit" || cmd == "\\q") {
        std::cout << "Goodbye!" << std::endl;
        exit(0);
    }
    else if (cmd == "help") {
        show_help();
    }
    else {
        // Если команда похожа на SQL или NLP, пробуем выполнить
        if (db && sql_adapter) {
            sql_adapter->execute(command);
        }
        else {
            std::cout << "No database opened. Please create or open a database first." << std::endl;
        }
    }
}

void ConsoleUI::run_sql_mode() {
    if (!db) {
        std::cout << "No database opened. Please create or open a database first." << std::endl;
        return;
    }

    std::cout << "\n=== SQL MODE (type 'exit' or '\\q' to return) ===" << std::endl;
    std::cout << "Enter SQL commands or type 'help' for SQL help" << std::endl;

    std::string sql;
    while (true) {
        std::cout << "SQL> ";
        std::getline(std::cin, sql);

        sql = SQLAdapter::trim(sql);
        if (sql.empty()) continue;

        if (sql == "exit" || sql == "\\q" || sql == "quit") {
            break;
        }

        if (sql == "help") {
            std::cout << "\nSupported SQL commands:\n";
            std::cout << "  CREATE TABLE name (col1 type1, col2 type2, ...)\n";
            std::cout << "  INSERT INTO table (col1, col2) VALUES (val1, val2)\n";
            std::cout << "  SELECT * FROM table [WHERE condition]\n";
            std::cout << "  UPDATE table SET col1=val1 WHERE condition\n";
            std::cout << "  DELETE FROM table WHERE condition\n";
            std::cout << "  DROP TABLE name\n";
            std::cout << "  SHOW TABLES\n";
            std::cout << "  DESCRIBE table\n";
            continue;
        }

        try {
            auto start = std::chrono::high_resolution_clock::now();
            sql_adapter->execute(sql);
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
            std::cout << "Time: " << duration.count() << " μs\n";
        }
        catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << std::endl;
        }
    }
}

void ConsoleUI::run_nlp_mode() {
    if (!db) {
        std::cout << " No database opened. Please create or open a database first." << std::endl;
        return;
    }

    if (!llama_integration) {
        std::cout << " NLP is not initialized." << std::endl;
        return;
    }
    std::string command_line =
        "cd /d C:\\Users\\serge\\Desktop\\Proglang1Proj\\ProgLangProj1\\llama\\llama.cpp\\build\\bin\\Release && llama-cli.exe -m ..\\..\\..\\models\\tinyllama-1.1b-chat-v1.0.Q4_K_M.gguf --ctx-size 4096 --temp 0.1\"";

    system(command_line.c_str());
    std::cout << "\n=== NATURAL LANGUAGE MODE (type 'exit' or '\\q' to return) ===" << std::endl;

    if (llama_integration->is_fallback_mode()) {
        std::cout << "  Running in FALLBACK MODE (simple pattern matching)" << std::endl;
        std::cout << "Examples: 'show comments', 'find users', 'count news'" << std::endl;
    }
    else {
        std::cout << " Running with NEURAL NETWORK" << std::endl;
        std::cout << "Examples: 'Show all users', 'Find products under $100'" << std::endl;
        std::cout << "          'How many orders?', 'Add new user John age 25'" << std::endl;
    }

    std::string query;
    while (true) {
        std::cout << "\nNLP> ";
        std::getline(std::cin, query);

        query = SQLAdapter::trim(query);
        if (query.empty()) continue;

        if (query == "exit" || query == "\\q" || query == "quit") {
            break;
        }

        if (query == "help") {
            std::cout << "\nExamples:" << std::endl;
            if (llama_integration->is_fallback_mode()) {
                std::cout << "  - 'show all comments'" << std::endl;
                std::cout << "  - 'find users from London'" << std::endl;
                std::cout << "  - 'count news'" << std::endl;
                std::cout << "  - 'news where id 2'" << std::endl;
            }
            else {
                std::cout << "  - 'Show all users from London'" << std::endl;
                std::cout << "  - 'Find products under 100 dollars'" << std::endl;
                std::cout << "  - 'How many orders yesterday?'" << std::endl;
                std::cout << "  - 'Add new user Anna age 28 email anna@mail.com'" << std::endl;
            }
            continue;
        }

        // Обработка NLP запроса
        auto start_time = std::chrono::high_resolution_clock::now();

        std::string sql_query = process_natural_language(query);

        auto conversion_time = std::chrono::high_resolution_clock::now();
        auto conversion_duration = std::chrono::duration_cast<std::chrono::milliseconds>(conversion_time - start_time);

        if (!sql_query.empty()) {
            std::cout << "\n[Generated SQL]: " << sql_query << std::endl;
            std::cout << "[Conversion time]: " << conversion_duration.count() << " ms" << std::endl;

            std::cout << "\nExecuting SQL..." << std::endl;

            try {
                sql_adapter->execute(sql_query);
            }
            catch (const std::exception& e) {
                std::cerr << "SQL error: " << e.what() << std::endl;
                std::cout << "Try rephrasing your query." << std::endl;
            }
        }
        else {
            std::cout << " Could not generate SQL. Try using simpler language." << std::endl;
        }
    }
}

std::string ConsoleUI::process_natural_language(const std::string& query) {
    if (!llama_integration) {
        return "";
    }

    return llama_integration->natural_language_to_sql(query);
}

void ConsoleUI::run_test_mode() {
    if (!db) {
        std::cout << "No database opened. Using test databases..." << std::endl;
    }

    std::cout << "\n=== PERFORMANCE TESTS ===" << std::endl;

    try {
        test_O1_insertion();
        std::cout << "\n";
        test_On_selection();
        std::cout << "\n";
        test_Onm_update();
    }
    catch (const std::exception& e) {
        std::cerr << "Test error: " << e.what() << std::endl;
    }

    std::cout << "\nTests completed.\n";
}

void ConsoleUI::run_batch_mode(const std::string& filename) {
    if (!db) {
        std::cout << "No database opened. Please create or open a database first." << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Cannot open script file: " << filename << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        line = SQLAdapter::trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::cout << "\nExecuting: " << line << std::endl;
        handle_command(line);
    }
}

void ConsoleUI::show_welcome() {
    std::cout << "\n" << std::string(50, '=') << std::endl;
    std::cout << "    LLP DATABASE MANAGEMENT SYSTEM" << std::endl;
    std::cout << "       with AI-Powered NLP" << std::endl;
    std::cout << std::string(50, '=') << std::endl;

    std::cout << "\nFeatures:" << std::endl;
    std::cout << "  • SQL database engine" << std::endl;
    std::cout << "  • Natural Language to SQL" << std::endl;
    std::cout << "  • High performance storage" << std::endl;

    if (llama_integration) {
        if (llama_integration->is_ready() && !llama_integration->is_fallback_mode()) {
            std::cout << "\n NLP: ENABLED (Neural Network)" << std::endl;
        }
        else if (llama_integration->is_fallback_mode()) {
            std::cout << "\n  NLP: FALLBACK MODE (Pattern Matching)" << std::endl;
        }
        else {
            std::cout << "\n NLP: DISABLED" << std::endl;
        }
    }
    else {
        std::cout << "\n NLP: NOT INITIALIZED" << std::endl;
    }

    std::cout << "\nType 'help' for commands" << std::endl;
    std::cout << "Type 'exit' or '\\q' to quit" << std::endl;
    std::cout << std::string(50, '=') << std::endl;
}

void ConsoleUI::show_status() {
    std::cout << "\n=== SYSTEM STATUS ===" << std::endl;

    if (db) {
        std::cout << "Database: " << current_db_path << std::endl;
        std::cout << "Size: " << db->get_file_size() << " bytes" << std::endl;
    }
    else {
        std::cout << "No database opened" << std::endl;
    }

    if (llama_integration) {
        std::cout << llama_integration->get_status() << std::endl;
    }
    else {
        std::cout << "NLP: NOT INITIALIZED" << std::endl;
    }
}

void ConsoleUI::show_help() {
    std::cout << "\n=== HELP ===" << std::endl;
    std::cout << "Commands:" << std::endl;
    std::cout << "  1. create_db  - Create new database" << std::endl;
    std::cout << "  2. open_db    - Open existing database" << std::endl;
    std::cout << "  3. sql        - Enter SQL mode" << std::endl;
    std::cout << "  4. test       - Run performance tests" << std::endl;
    std::cout << "  5. nlp        - Natural Language mode" << std::endl;
    //std::cout << "  6. status     - Show system status" << std::endl;
    //std::cout << "  7. benchmark  - Benchmark NLP performance" << std::endl;
    std::cout << "  0. exit       - Exit program" << std::endl;

    std::cout << "\nSQL Examples:" << std::endl;
    std::cout << "  CREATE TABLE users (id INT, name VARCHAR(50))" << std::endl;
    std::cout << "  INSERT INTO users VALUES (1, 'John')" << std::endl;
    std::cout << "  SELECT * FROM users" << std::endl;

    std::cout << "\nNLP Examples:" << std::endl;
    std::cout << "  Show all users" << std::endl;
    std::cout << "  Find products under $100" << std::endl;
    std::cout << "  Add new user John age 25" << std::endl;
}

void ConsoleUI::create_database() {
    std::cout << "Enter database name: ";
    std::string name;
    std::getline(std::cin, name);

    if (name.empty()) {
        std::cout << "Database name cannot be empty." << std::endl;
        return;
    }

    current_db_path = name + ".db";
    try {
        db = std::make_shared<Database>(current_db_path, true);
        sql_adapter = std::make_unique<SQLAdapter>(*db);

        std::cout << " Database '" << current_db_path << "' created." << std::endl;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        db.reset();
        sql_adapter.reset();
    }
}

void ConsoleUI::open_database() {
    std::cout << "Enter database filename: ";
    std::string filename;
    std::getline(std::cin, filename);

    if (filename.empty()) {
        std::cout << "Filename cannot be empty." << std::endl;
        return;
    }

    try {
        current_db_path = filename;
        db = std::make_shared<Database>(current_db_path, false);
        sql_adapter = std::make_unique<SQLAdapter>(*db);

        std::cout << " Database '" << current_db_path << "' opened." << std::endl;
        std::cout << "Size: " << db->get_file_size() << " bytes" << std::endl;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        db.reset();
        sql_adapter.reset();
    }
}

void ConsoleUI::list_tables() {
    if (!db) {
        std::cout << "No database opened." << std::endl;
        return;
    }

    sql_adapter->execute("SHOW TABLES");
}

void ConsoleUI::show_table_info() {
    if (!db) {
        std::cout << "No database opened." << std::endl;
        return;
    }

    std::cout << "Enter table name: ";
    std::string table_name;
    std::getline(std::cin, table_name);

    sql_adapter->execute("DESCRIBE " + table_name);
}