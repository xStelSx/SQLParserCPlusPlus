#ifndef SQL_ADAPTER_H
#define SQL_ADAPTER_H

#include "database.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>

struct SQLCommand {
    enum Type {
        CREATE_TABLE,
        DROP_TABLE,
        INSERT,
        SELECT,
        UPDATE,
        DELETE,
        CREATE_INDEX,
        DROP_INDEX,
        SHOW_TABLES,
        DESCRIBE_TABLE,
        JOIN,
        UNKNOWN
    };

    Type type;
    std::string table_name;
    std::vector<std::pair<std::string, std::string>> columns; // name -> type
    std::vector<std::pair<std::string, std::string>> values;  // column -> value
    std::vector<std::string> select_columns;
    std::vector<std::pair<std::string, std::string>> set_clauses; // column -> new_value
    std::vector<std::pair<std::string, std::string>> where_conditions; // column -> value
    std::string index_column;
    std::string where_operator; // "=", ">", "<", "LIKE"

    // Поля для JOIN
    std::string join_type; // INNER, LEFT, RIGHT
    std::string join_table;
    std::string join_on_left;
    std::string join_on_right;
    std::vector<std::string> extra_where_conditions; // Дополнительные условия WHERE после JOIN

    SQLCommand() : type(UNKNOWN), where_operator("="), join_type("INNER") {}
};

class SQLAdapter {
private:
    Database& db;

    SQLCommand parse(const std::string& sql);
    SQLCommand parse_create_table(const std::vector<std::string>& tokens);
    SQLCommand parse_drop_table(const std::vector<std::string>& tokens);
    SQLCommand parse_insert(const std::vector<std::string>& tokens);
    SQLCommand parse_select(const std::vector<std::string>& tokens);
    SQLCommand parse_update(const std::vector<std::string>& tokens);
    SQLCommand parse_delete(const std::vector<std::string>& tokens);
    SQLCommand parse_create_index(const std::vector<std::string>& tokens);
    SQLCommand parse_drop_index(const std::vector<std::string>& tokens);
    SQLCommand parse_show_tables(const std::vector<std::string>& tokens);
    SQLCommand parse_describe(const std::vector<std::string>& tokens);
    SQLCommand parse_join(const std::vector<std::string>& tokens);

    std::vector<std::string> tokenize(const std::string& sql);
    std::string extract_value(const std::string& token);
    std::string extract_column_name(const std::string& qualified_name);

    void execute_create_table(const SQLCommand& cmd);
    void execute_drop_table(const SQLCommand& cmd);
    void execute_insert(const SQLCommand& cmd);
    void execute_select(const SQLCommand& cmd);
    void execute_update(const SQLCommand& cmd);
    void execute_delete(const SQLCommand& cmd);
    void execute_create_index(const SQLCommand& cmd);
    void execute_drop_index(const SQLCommand& cmd);
    void execute_show_tables(const SQLCommand& cmd);
    void execute_describe_table(const SQLCommand& cmd);
    void execute_join(const SQLCommand& cmd);

    // Вспомогательные методы для JOIN
    std::vector<std::pair<Row, Row>> perform_inner_join(
        const SQLCommand& cmd,
        std::shared_ptr<Table> table1,
        std::shared_ptr<Table> table2
    );

    std::vector<std::pair<Row, Row>> perform_left_join(
        const SQLCommand& cmd,
        std::shared_ptr<Table> table1,
        std::shared_ptr<Table> table2
    );

    std::vector<std::pair<Row, Row>> perform_right_join(
        const SQLCommand& cmd,
        std::shared_ptr<Table> table1,
        std::shared_ptr<Table> table2
    );

    bool rows_match(
        const Row& row1,
        const Row& row2,
        const std::string& col1_name,
        const std::string& col2_name
    );

    Row create_null_row(const Schema& schema);
    void display_join_results(
        const std::vector<std::pair<Row, Row>>& joined_rows,
        const Schema& schema1,
        const Schema& schema2,
        const SQLCommand& cmd
    );

public:
    SQLAdapter(Database& database);

    void execute(const std::string& sql);
    void execute_file(const std::string& filename);

    // Полезные утилиты
    static std::string to_lower(const std::string& str);
    static std::string trim(const std::string& str);
    static std::vector<std::string> split(const std::string& str, char delimiter);
    static bool contains(const std::string& str, const std::string& substr);

    // Для отладки
    void print_command(const SQLCommand& cmd) const;
};

#endif // SQL_ADAPTER_H