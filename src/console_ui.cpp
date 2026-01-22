#include "console_ui.h"
#include "complete_tests.h"  // Добавлен include
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <fstream>
#include <chrono>

ConsoleUI::ConsoleUI() : db(nullptr), sql_adapter(nullptr), interactive_mode(true) {}

static std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";

    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}


void ConsoleUI::run() {
    show_welcome();

    bool running = true;

    while (running) {
        if (interactive_mode) {
            show_menu();
        }

        std::string command;
        if (interactive_mode) {
            std::cout << "\n> ";
        }

        if (!std::getline(std::cin, command)) {
            break; // EOF или ошибка ввода
        }

        if (command.empty() && !interactive_mode) {
            break; // Завершение скрипта
        }

        if (command == "exit" || command == "quit") {
            running = false;
            std::cout << "Goodbye!" << std::endl;
        }
        else if (command == "help") {
            show_help();
        }
        else if (command == "status") {
            show_status();
        }
        else {
            handle_command(command);
        }
    }
}

void ConsoleUI::run_script(const std::string& script_file) {
    interactive_mode = false;

    std::ifstream file(script_file);
    if (!file.is_open()) {
        std::cerr << "Cannot open script file: " << script_file << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue; // Пропускаем пустые строки и комментарии
        }

        std::cout << "\nExecuting: " << line << std::endl;
        handle_command(line);
    }

    interactive_mode = true;
}

void ConsoleUI::show_welcome() {
    //std::cout << "========================================\n";
    //std::cout << "     LLP DATABASE MANAGEMENT SYSTEM     \n";
    //std::cout << "     C++ Implementation v1.0           \n";
    //std::cout << "========================================\n\n";

    //std::cout << "Features:\n";
    //std::cout << "  - O(1) insertion with paged file storage\n";
    //std::cout << "  - O(n) selection with condition support\n";
    //std::cout << "  - O(n*m) update operations\n";
    //std::cout << "  - Index support for fast lookups\n";
    //std::cout << "  - SQL-like query language\n";
    //std::cout << "  - Cross-platform (Windows/*NIX)\n\n";

    //std::cout << "Type 'help' for available commands\n";
    //std::cout << "Type 'exit' to quit\n\n";
}

void ConsoleUI::show_menu() {
    std::cout << "\n=== MAIN MENU ===\n";
    std::cout << "1.  create_db    - Create new database\n";
    std::cout << "2.  open_db      - Open existing database\n";
    std::cout << "3.  sql          - Enter SQL mode\n";
    std::cout << "4.  test         - Run performance tests\n";
    /* std::cout << "5.  list         - List all tables\n";
     std::cout << "6.  desc <table> - Show table information\n";
     std::cout << "7.  info         - Show database information\n";
     std::cout << "8.  compact      - Compact database (remove deleted rows)\n";
     std::cout << "9.  run <file>   - Execute SQL script\n";
     std::cout << "10. help         - Show help\n";
     std::cout << "11. status       - Show current status\n";
     std::cout << "12. exit         - Exit program\n";*/
}

void ConsoleUI::show_status() {
    std::cout << "\n=== CURRENT STATUS ===\n";
    if (db) {
        std::cout << "Database: " << current_db_path << "\n";
        std::cout << "File size: " << db->get_file_size() << " bytes\n";
        // TODO: Добавить информацию о таблицах
    }
    else {
        std::cout << "No database opened\n";
    }
}

void ConsoleUI::handle_command(const std::string& command) {
    std::vector<std::string> tokens = SQLAdapter::split(command, ' ');
    if (tokens.empty()) return;

    std::string cmd = tokens[0];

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
    else if (cmd == "5" || cmd == "full_test") {
        run_complete_tests();  // Теперь будет работать
        // list_tables();
    }
    else if (cmd == "6" || cmd == "desc") {
        if (tokens.size() > 1) {
            // Прямой вызов DESCRIBE через SQL
            std::string sql = "DESCRIBE " + tokens[1];
            sql_adapter->execute(sql);
        }
        else {
            show_table_info();
        }
    }
    else if (cmd == "7" || cmd == "info") {
        show_database_info();
    }
    else if (cmd == "8" || cmd == "compact") {
        compact_database();
    }
    else if (cmd == "9" || cmd == "run") {
        if (tokens.size() > 1) {
            run_batch_mode(tokens[1]);
        }
        else {
            std::cout << "Usage: run <filename>\n";
        }
    }
    else if (cmd == "status") {
        show_status();
    }
    else if (cmd == "help") {
        show_help();
    }
    else if (cmd.find("create") == 0 || cmd.find("insert") == 0 ||
        cmd.find("select") == 0 || cmd.find("update") == 0 ||
        cmd.find("delete") == 0 || cmd.find("drop") == 0 ||
        cmd.find("show") == 0 || cmd.find("describe") == 0 ||
        cmd.find("desc") == 0) {
        // Это SQL команда - выполняем напрямую
        if (sql_adapter) {
            sql_adapter->execute(command);
        }
        else {
            std::cout << "No database opened. Please create or open a database first.\n";
        }
    }
    else {
        std::cout << "Unknown command. Type 'help' for available commands.\n";
    }
}

void ConsoleUI::create_database() {
    std::cout << "Enter database name (without extension): ";
    std::string name;
    std::getline(std::cin, name);

    if (name.empty()) {
        std::cout << "Database name cannot be empty.\n";
        return;
    }

    current_db_path = name + ".db";
    try {
        db = std::make_shared<Database>(current_db_path, true);
        sql_adapter = std::make_unique<SQLAdapter>(*db);

        std::cout << "Database '" << current_db_path << "' created successfully.\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Error creating database: " << e.what() << std::endl;
        db.reset();
        sql_adapter.reset();
    }
}

void ConsoleUI::open_database() {
    std::cout << "Enter database filename: ";
    std::string filename;
    std::getline(std::cin, filename);

    if (filename.empty()) {
        std::cout << "Filename cannot be empty.\n";
        return;
    }

    try {
        current_db_path = filename;
        db = std::make_shared<Database>(current_db_path, false);
        sql_adapter = std::make_unique<SQLAdapter>(*db);

        std::cout << "Database '" << current_db_path << "' opened successfully.\n";
        std::cout << "File size: " << db->get_file_size() << " bytes\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Error opening database: " << e.what() << std::endl;
        db.reset();
        sql_adapter.reset();
    }
}

void ConsoleUI::run_sql_mode() {
    if (!db) {
        std::cout << "No database opened. Please create or open a database first.\n";
        return;
    }

    std::cout << "\n=== SQL MODE === (type 'exit' or 'back' to return to menu)\n";
    std::cout << "Enter SQL commands (CREATE TABLE, INSERT, SELECT, UPDATE, DELETE, etc.)\n\n";

    std::string sql;
    while (true) {
        std::cout << "SQL> ";
        std::getline(std::cin, sql);

        sql = SQLAdapter::trim(sql);
        if (sql.empty()) continue;

        if (sql == "back" || sql == "exit" || sql == "quit") {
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
            std::cout << "  CREATE INDEX ON table(column)\n";
            std::cout << "  SHOW TABLES\n";
            std::cout << "  DESCRIBE table\n";
            continue;
        }

        auto start = std::chrono::high_resolution_clock::now();
        sql_adapter->execute(sql);
        auto end = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::cout << "Execution time: " << duration.count() << " μs\n";
    }
}

void ConsoleUI::run_complete_tests() {
    std::cout << "\nЗапуск полного комплекса тестов...\n";
    std::cout << "Это займет некоторое время (1-5 минут)\n";
    std::cout << "Результаты будут сохранены в папке test_results/\n\n";

    ::run_complete_tests();  // Теперь функция доступна

    std::cout << "\nДля построения графиков запустите: python plot_performance.py\n";
}

void ConsoleUI::run_test_mode() {
    if (!db) {
        std::cout << "No database opened. Using test databases...\n";
    }

    std::cout << "\n=== PERFORMANCE TESTS ===\n";
    std::cout << "These tests demonstrate the O(1), O(n), and O(n*m) complexities\n\n";

    // Запускаем существующие тесты
    try {
        test_O1_insertion();
        std::cout << "\n";

        test_On_selection();
        std::cout << "\n";

        test_Onm_update();
        std::cout << "\n";

        test_O1_memory();
        std::cout << "\n";

        test_file_size_growth();
    }
    catch (const std::exception& e) {
        std::cerr << "Test error: " << e.what() << std::endl;
    }

    std::cout << "\nAll tests completed.\n";
}

void ConsoleUI::run_batch_mode(const std::string& filename) {
    if (!db) {
        std::cout << "No database opened. Please create or open a database first.\n";
        return;
    }

    run_script(filename);
}

void ConsoleUI::list_tables() {
    if (!db) {
        std::cout << "No database opened.\n";
        return;
    }

    // Вместо этого выполняем SQL команду
    sql_adapter->execute("SHOW TABLES");
}

void ConsoleUI::show_table_info() {
    if (!db) {
        std::cout << "No database opened.\n";
        return;
    }

    std::cout << "Enter table name: ";
    std::string table_name;
    std::getline(std::cin, table_name);

    sql_adapter->execute("DESCRIBE " + table_name);
}

void ConsoleUI::show_database_info() {
    if (!db) {
        std::cout << "No database opened.\n";
        return;
    }

    std::cout << "\n=== DATABASE INFORMATION ===\n";
    std::cout << "File: " << current_db_path << "\n";
    std::cout << "Size: " << db->get_file_size() << " bytes\n";
    std::cout << "Pages: " << (db->get_file_size() + PAGE_SIZE - 1) / PAGE_SIZE << "\n";
    // TODO: Добавить больше информации
}

void ConsoleUI::compact_database() {
    if (!db) {
        std::cout << "No database opened.\n";
        return;
    }

    std::cout << "Compaction not fully implemented yet.\n";
    // TODO: Реализовать компактификацию
}

void ConsoleUI::show_help() {
    std::cout << "\n=== HELP ===\n";
    std::cout << "Available commands:\n";
    std::cout << "  Menu commands:\n";
    std::cout << "    create_db    - Create a new database\n";
    std::cout << "    open_db      - Open an existing database\n";
    std::cout << "    sql          - Enter SQL command mode\n";
    std::cout << "    test         - Run performance tests\n";
    std::cout << "    list         - List all tables\n";
    std::cout << "    desc <table> - Show table structure\n";
    std::cout << "    info         - Show database information\n";
    std::cout << "    compact      - Compact database\n";
    std::cout << "    run <file>   - Execute SQL script\n";
    std::cout << "    status       - Show current status\n";
    std::cout << "    help         - Show this help\n";
    std::cout << "    exit         - Exit program\n\n";

    std::cout << "  Direct SQL commands (can be used from main menu):\n";
    std::cout << "    CREATE TABLE ...\n";
    std::cout << "    INSERT INTO ...\n";
    std::cout << "    SELECT ...\n";
    std::cout << "    UPDATE ...\n";
    std::cout << "    DELETE ...\n";
    std::cout << "    DROP TABLE ...\n";
    std::cout << "    CREATE INDEX ...\n";
    std::cout << "    SHOW TABLES\n";
    std::cout << "    DESCRIBE ...\n\n";

    std::cout << "Examples:\n";
    std::cout << "  CREATE TABLE users (id INTEGER, name VARCHAR(50), age INTEGER)\n";
    std::cout << "  INSERT INTO users (id, name, age) VALUES (1, 'John', 25)\n";
    std::cout << "  SELECT * FROM users WHERE age > 20\n";
    std::cout << "  CREATE INDEX ON users(id)\n";
}