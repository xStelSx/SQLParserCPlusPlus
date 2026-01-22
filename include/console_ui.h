#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "database.h"
#include "sql_adapter.h"
#include "query.h"
#include <string>
#include <memory>
#include <vector>

class ConsoleUI {
private:
    std::shared_ptr<Database> db;
    std::unique_ptr<SQLAdapter> sql_adapter;
    std::string current_db_path;
    bool interactive_mode;

    void show_menu();
    void handle_command(const std::string& command);
    void run_sql_mode();
    void run_test_mode();
    void run_batch_mode(const std::string& filename);
    void show_help();
    void show_welcome();
    void show_status();
    void run_complete_tests();


    // Команды
    void create_database();
    void open_database();
    void list_tables();
    void show_table_info();
    void run_performance_tests();
    void compact_database();
    void show_database_info();

public:
    ConsoleUI();
    void run();
    void run_script(const std::string& script_file);
};

#endif // CONSOLE_UI_H