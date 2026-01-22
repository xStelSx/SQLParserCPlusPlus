#include "sql_adapter.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <chrono>
#include <map>

SQLAdapter::SQLAdapter(Database& database) : db(database) {
    std::cout << "[SQL ADAPTER] Created with database reference" << std::endl;
}

void SQLAdapter::execute(const std::string& sql) {
    try {
        std::cout << "\n═══════════════════════════════════════════════════════════" << std::endl;
        std::cout << "[SQL EXECUTE] START: " << sql << std::endl;

        auto start_time = std::chrono::high_resolution_clock::now();

        // Парсим SQL
        std::cout << "[SQL EXECUTE] Parsing SQL..." << std::endl;
        SQLCommand cmd = parse(sql);

        auto parse_time = std::chrono::high_resolution_clock::now();
        auto parse_duration = std::chrono::duration_cast<std::chrono::microseconds>(parse_time - start_time);

        // Детальная отладка распарсенной команды
        std::cout << "[SQL EXECUTE] PARSED COMMAND:" << std::endl;
        std::cout << "  Type: ";
        switch (cmd.type) {
        case SQLCommand::CREATE_TABLE: std::cout << "CREATE_TABLE"; break;
        case SQLCommand::DROP_TABLE: std::cout << "DROP_TABLE"; break;
        case SQLCommand::INSERT: std::cout << "INSERT"; break;
        case SQLCommand::SELECT: std::cout << "SELECT"; break;
        case SQLCommand::UPDATE: std::cout << "UPDATE"; break;
        case SQLCommand::DELETE: std::cout << "DELETE"; break;
        case SQLCommand::CREATE_INDEX: std::cout << "CREATE_INDEX"; break;
        case SQLCommand::DROP_INDEX: std::cout << "DROP_INDEX"; break;
        case SQLCommand::SHOW_TABLES: std::cout << "SHOW TABLES"; break;
        case SQLCommand::DESCRIBE_TABLE: std::cout << "DESCRIBE_TABLE"; break;
        case SQLCommand::JOIN: std::cout << "JOIN"; break;
        case SQLCommand::UNKNOWN: std::cout << "UNKNOWN"; break;
        }
        std::cout << std::endl;

        std::cout << "  Table name: '" << cmd.table_name << "'" << std::endl;
        std::cout << "  Parse time: " << parse_duration.count() << " ms" << std::endl;

        // Выполняем команду в зависимости от типа
        std::cout << "[SQL EXECUTE] Executing command..." << std::endl;
        switch (cmd.type) {
        case SQLCommand::CREATE_TABLE:
            execute_create_table(cmd);
            break;
        case SQLCommand::DROP_TABLE:
            execute_drop_table(cmd);
            break;
        case SQLCommand::INSERT:
            execute_insert(cmd);
            break;
        case SQLCommand::SELECT:
            execute_select(cmd);
            break;
        case SQLCommand::UPDATE:
            execute_update(cmd);
            break;
        case SQLCommand::DELETE:
            execute_delete(cmd);
            break;
        case SQLCommand::CREATE_INDEX:
            execute_create_index(cmd);
            break;
        case SQLCommand::DROP_INDEX:
            execute_drop_index(cmd);
            break;
        case SQLCommand::SHOW_TABLES:
            execute_show_tables(cmd);
            break;
        case SQLCommand::DESCRIBE_TABLE:
            execute_describe_table(cmd);
            break;
        case SQLCommand::JOIN:
            execute_join(cmd);
            break;
        case SQLCommand::UNKNOWN:
            std::cout << "Unknown SQL command or syntax error" << std::endl;
            break;
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        std::cout << "[SQL EXECUTE] Total execution time: " << total_duration.count() << " ms" << std::endl;

    }
    catch (const std::exception& e) {
        std::cerr << "[SQL EXECUTE ERROR] " << e.what() << std::endl;
    }
}

void SQLAdapter::execute_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Cannot open file: " << filename << std::endl;
        return;
    }

    std::string line;
    std::string full_command;

    while (std::getline(file, line)) {
        line = trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        full_command += line + " ";

        if (line.back() == ';' || file.eof()) {
            if (!full_command.empty() && full_command.back() == ';') {
                full_command.pop_back();
            }

            if (!full_command.empty()) {
                execute(full_command);
            }
            full_command.clear();
        }
    }

    file.close();
}

SQLCommand SQLAdapter::parse(const std::string& sql) {
    std::cout << "[PARSE] Starting to parse SQL: '" << sql << "'" << std::endl;

    SQLCommand cmd;

    // Токенизация
    std::cout << "[PARSE] Tokenizing..." << std::endl;
    std::vector<std::string> tokens = tokenize(sql);

    if (tokens.empty()) {
        std::cout << "[PARSE] No tokens found!" << std::endl;
        cmd.type = SQLCommand::UNKNOWN;
        return cmd;
    }

    std::string first = to_lower(tokens[0]);
    std::cout << "[PARSE] First token: '" << first << "'" << std::endl;

    // Определяем тип команды
    if (first == "create") {
        if (tokens.size() > 1 && to_lower(tokens[1]) == "table") {
            std::cout << "[PARSE] Detected CREATE TABLE" << std::endl;
            return parse_create_table(tokens);
        }
        else if (tokens.size() > 1 && to_lower(tokens[1]) == "index") {
            std::cout << "[PARSE] Detected CREATE INDEX" << std::endl;
            return parse_create_index(tokens);
        }
    }
    else if (first == "insert") {
        std::cout << "[PARSE] Detected INSERT" << std::endl;
        return parse_insert(tokens);
    }
    else if (first == "select") {
        std::cout << "[PARSE] Detected SELECT" << std::endl;

        // Проверяем, содержит ли запрос JOIN
        bool has_join = false;
        for (const auto& token : tokens) {
            std::string token_lower = to_lower(token);
            if (token_lower == "join" || token_lower == "inner" ||
                token_lower == "left" || token_lower == "right") {
                has_join = true;
                std::cout << "[PARSE] Found JOIN keyword: " << token << std::endl;
                break;
            }
        }

        if (has_join) {
            std::cout << "[PARSE] Detected JOIN within SELECT" << std::endl;
            return parse_join(tokens);
        }
        return parse_select(tokens);
    }
    else if (first == "update") {
        std::cout << "[PARSE] Detected UPDATE" << std::endl;
        return parse_update(tokens);
    }
    else if (first == "delete") {
        std::cout << "[PARSE] Detected DELETE" << std::endl;
        return parse_delete(tokens);
    }
    else if (first == "drop") {
        if (tokens.size() > 1) {
            if (to_lower(tokens[1]) == "table") {
                std::cout << "[PARSE] Detected DROP TABLE" << std::endl;
                return parse_drop_table(tokens);
            }
            else if (to_lower(tokens[1]) == "index") {
                std::cout << "[PARSE] Detected DROP INDEX" << std::endl;
                return parse_drop_index(tokens);
            }
        }
    }
    else if (first == "show" && tokens.size() > 1 && to_lower(tokens[1]) == "tables") {
        std::cout << "[PARSE] Detected SHOW TABLES" << std::endl;
        return parse_show_tables(tokens);
    }
    else if (first == "describe" || (first == "desc" && tokens.size() > 1)) {
        std::cout << "[PARSE] Detected DESCRIBE" << std::endl;
        return parse_describe(tokens);
    }

    std::cout << "[PARSE] Unknown command type" << std::endl;
    cmd.type = SQLCommand::UNKNOWN;
    return cmd;
}

std::vector<std::string> SQLAdapter::tokenize(const std::string& sql) {
    std::cout << "[TOKENIZE] Input SQL: '" << sql << "'" << std::endl;

    std::vector<std::string> tokens;
    std::string token;
    bool in_quotes = false;
    char quote_char = 0;
    bool in_qualified_name = false;

    for (size_t i = 0; i < sql.length(); i++) {
        char c = sql[i];

        // Обработка кавычек
        if ((c == '\'' || c == '"') && (i == 0 || sql[i - 1] != '\\')) {
            if (!in_quotes) {
                // Начало строки в кавычках
                in_quotes = true;
                quote_char = c;
                if (!token.empty()) {
                    tokens.push_back(token);
                    std::cout << "[TOKENIZE] Added token (before quote): '" << token << "'" << std::endl;
                    token.clear();
                }
                token += c;
            }
            else if (c == quote_char) {
                // Конец строки в кавычках
                in_quotes = false;
                token += c;
                tokens.push_back(token);
                std::cout << "[TOKENIZE] Added quoted token: '" << token << "'" << std::endl;
                token.clear();
            }
            else {
                // Другая кавычка внутри строки
                token += c;
            }
        }
        // Пробелы вне кавычек разделяют токены
        else if (std::isspace(c) && !in_quotes) {
            if (!token.empty()) {
                tokens.push_back(token);
                std::cout << "[TOKENIZE] Added token (space): '" << token << "'" << std::endl;
                token.clear();
                in_qualified_name = false;
            }
        }
        // Специальные символы вне кавычек
        else if ((c == '(' || c == ')' || c == ',' || c == '=' || c == '>' ||
            c == '<' || c == '!' || c == ';') && !in_quotes) {
            if (!token.empty()) {
                tokens.push_back(token);
                std::cout << "[TOKENIZE] Added token (before special): '" << token << "'" << std::endl;
                token.clear();
            }

            // Обработка составных операторов (>=, <=, !=, <>)
            if ((c == '>' || c == '<' || c == '!') &&
                i + 1 < sql.length() && sql[i + 1] == '=') {
                std::string op = std::string(1, c) + "=";
                tokens.push_back(op);
                std::cout << "[TOKENIZE] Added operator: '" << op << "'" << std::endl;
                i++; // Пропускаем следующий символ
            }
            else if (c == '<' && i + 1 < sql.length() && sql[i + 1] == '>') {
                tokens.push_back("<>");
                std::cout << "[TOKENIZE] Added operator: '<>'" << std::endl;
                i++;
            }
            else {
                tokens.push_back(std::string(1, c));
                std::cout << "[TOKENIZE] Added special char: '" << c << "'" << std::endl;
            }
            in_qualified_name = false;
        }
        // Точка как часть квалифицированного имени (table.column)
        else if (c == '.' && !in_quotes) {
            if (!token.empty()) {
                token += c;
                in_qualified_name = true;
            }
        }
        else {
            token += c;
        }
    }

    // Не забываем последний токен
    if (!token.empty()) {
        tokens.push_back(token);
        std::cout << "[TOKENIZE] Added final token: '" << token << "'" << std::endl;
    }

    std::cout << "[TOKENIZE] Total tokens: " << tokens.size() << std::endl;
    std::cout << "[TOKENIZE] Tokens list: ";
    for (size_t i = 0; i < tokens.size(); i++) {
        std::cout << "[" << i << "]='" << tokens[i] << "' ";
    }
    std::cout << std::endl;

    return tokens;
}

SQLCommand SQLAdapter::parse_create_table(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE CREATE TABLE] Starting with " << tokens.size() << " tokens" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::CREATE_TABLE;

    if (tokens.size() < 4) {
        std::cout << "[PARSE CREATE TABLE] Error: Not enough tokens" << std::endl;
        return cmd;
    }

    // Третий токен должен быть именем таблицы (CREATE TABLE name ...)
    cmd.table_name = tokens[2];
    std::cout << "[PARSE CREATE TABLE] Table name extracted: '" << cmd.table_name << "'" << std::endl;

    // Ищем открывающую скобку
    int bracket_start = -1;
    for (size_t i = 3; i < tokens.size(); i++) {
        if (tokens[i] == "(") {
            bracket_start = i;
            std::cout << "[PARSE CREATE TABLE] Found '(' at position " << i << std::endl;
            break;
        }
    }

    if (bracket_start == -1) {
        std::cout << "[PARSE CREATE TABLE] Error: No opening bracket found" << std::endl;
        return cmd;
    }

    // Парсим столбцы
    std::string current_column;
    std::string current_type;
    bool expecting_type = false;
    int column_count = 0;

    for (size_t i = bracket_start + 1; i < tokens.size(); i++) {
        std::string token = tokens[i];
        std::cout << "[PARSE CREATE TABLE] Processing token [" << i << "]: '" << token << "'" << std::endl;

        if (token == ")") {
            // Конец определения столбцов
            std::cout << "[PARSE CREATE TABLE] Found ')', ending column parsing" << std::endl;
            if (!current_column.empty() && !current_type.empty()) {
                cmd.columns.push_back({ current_column, current_type });
                std::cout << "[PARSE CREATE TABLE] Added final column: " << current_column
                    << " -> " << current_type << std::endl;
                column_count++;
            }
            break;
        }

        if (token == ",") {
            // Конец определения текущего столбца
            std::cout << "[PARSE CREATE TABLE] Found ',', finishing current column" << std::endl;
            if (!current_column.empty() && !current_type.empty()) {
                cmd.columns.push_back({ current_column, current_type });
                std::cout << "[PARSE CREATE TABLE] Added column " << column_count << ": "
                    << current_column << " -> " << current_type << std::endl;
                column_count++;
                current_column.clear();
                current_type.clear();
                expecting_type = false;
            }
            continue;
        }

        // Обработка VARCHAR(30)
        if (to_lower(token) == "varchar") {
            current_type = "varchar";
            std::cout << "[PARSE CREATE TABLE] Found VARCHAR type" << std::endl;

            // Проверяем следующий токен на размер
            if (i + 1 < tokens.size() && tokens[i + 1] == "(") {
                i++; // Пропускаем '('
                std::cout << "[PARSE CREATE TABLE] Found '(' after VARCHAR" << std::endl;

                if (i + 1 < tokens.size()) {
                    i++;
                    std::string size_token = tokens[i];
                    current_type += "(" + size_token + ")";
                    std::cout << "[PARSE CREATE TABLE] Added size to VARCHAR: " << current_type << std::endl;

                    // Пропускаем ')' 
                    if (i + 1 < tokens.size() && tokens[i + 1] == ")") {
                        i++;
                        std::cout << "[PARSE CREATE TABLE] Found ')' after size" << std::endl;
                    }
                }
            }
            continue;
        }

        // Если ждем тип, а это не ключевое слово
        if (expecting_type) {
            current_type = to_lower(token);
            expecting_type = false;
            std::cout << "[PARSE CREATE TABLE] Set column type: " << current_type << std::endl;
        }
        else {
            // Это имя столбца
            current_column = token;
            expecting_type = true;
            std::cout << "[PARSE CREATE TABLE] Set column name: " << current_column << std::endl;
        }
    }

    std::cout << "[PARSE CREATE TABLE] Finished parsing " << column_count << " columns" << std::endl;
    return cmd;
}

SQLCommand SQLAdapter::parse_drop_table(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE DROP TABLE] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::DROP_TABLE;

    if (tokens.size() >= 3) {
        cmd.table_name = tokens[2];
        std::cout << "[PARSE DROP TABLE] Table name: '" << cmd.table_name << "'" << std::endl;
    }
    else {
        std::cout << "[PARSE DROP TABLE] Error: Not enough tokens" << std::endl;
    }

    return cmd;
}

SQLCommand SQLAdapter::parse_insert(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE INSERT] Starting with " << tokens.size() << " tokens" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::INSERT;

    if (tokens.size() < 6 || to_lower(tokens[1]) != "into") {
        std::cout << "[PARSE INSERT] Error: Invalid syntax" << std::endl;
        return cmd;
    }

    cmd.table_name = tokens[2];
    std::cout << "[PARSE INSERT] Table name: '" << cmd.table_name << "'" << std::endl;

    // Определяем формат
    bool has_column_list = false;
    size_t values_index = 0;

    for (size_t i = 3; i < tokens.size(); i++) {
        if (to_lower(tokens[i]) == "values") {
            values_index = i;
            if (i > 3 && tokens[3] == "(") {
                has_column_list = true;
            }
            std::cout << "[PARSE INSERT] Found VALUES at index " << i
                << ", has_column_list=" << has_column_list << std::endl;
            break;
        }
    }

    if (values_index == 0) {
        std::cout << "[PARSE INSERT] Error: No VALUES clause" << std::endl;
        return cmd;
    }

    // Парсим список столбцов если есть
    if (has_column_list) {
        std::cout << "[PARSE INSERT] Parsing column list..." << std::endl;
        for (size_t i = 4; i < values_index; i++) {
            if (tokens[i] == ")") break;
            if (tokens[i] != ",") {
                cmd.values.push_back({ tokens[i], "" });
                std::cout << "[PARSE INSERT] Added column: " << tokens[i] << std::endl;
            }
        }
    }

    // Парсим значения
    bool in_values = false;
    std::vector<std::string> value_list;

    for (size_t i = values_index + 1; i < tokens.size(); i++) {
        std::string token = tokens[i];

        if (token == "(") {
            in_values = true;
            std::cout << "[PARSE INSERT] Entering values section" << std::endl;
            continue;
        }

        if (token == ")") {
            in_values = false;
            std::cout << "[PARSE INSERT] Leaving values section" << std::endl;
            break;
        }

        if (in_values && token != ",") {
            std::string value = extract_value(token);
            value_list.push_back(value);
            std::cout << "[PARSE INSERT] Found value: '" << value << "'" << std::endl;
        }
    }

    // Сопоставляем
    if (has_column_list) {
        for (size_t i = 0; i < cmd.values.size() && i < value_list.size(); i++) {
            cmd.values[i].second = value_list[i];
        }
    }
    else {
        for (size_t i = 0; i < value_list.size(); i++) {
            cmd.values.push_back({ "", value_list[i] });
        }
    }

    std::cout << "[PARSE INSERT] Parsed " << cmd.values.size() << " values" << std::endl;
    return cmd;
}

SQLCommand SQLAdapter::parse_select(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE SELECT] Starting with " << tokens.size() << " tokens" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::SELECT;

    if (tokens.size() < 4) {
        std::cout << "[PARSE SELECT] Error: Not enough tokens" << std::endl;
        return cmd;
    }

    // Обрабатываем список столбцов
    size_t i = 1; // Пропускаем SELECT
    std::cout << "[PARSE SELECT] Parsing column list from position " << i << std::endl;

    bool found_from = false;

    while (i < tokens.size()) {
        std::cout << "[PARSE SELECT] Token[" << i << "]: '" << tokens[i] << "'" << std::endl;

        if (to_lower(tokens[i]) == "from") {
            found_from = true;
            std::cout << "[PARSE SELECT] Found FROM at position " << i << std::endl;
            i++; // Переходим к имени таблицы
            break;
        }

        if (tokens[i] == "*") {
            cmd.select_columns.clear();
            cmd.select_columns.push_back("*");
            std::cout << "[PARSE SELECT] Using SELECT *" << std::endl;
            i++;
        }
        else if (tokens[i] != ",") {
            cmd.select_columns.push_back(tokens[i]);
            std::cout << "[PARSE SELECT] Added column to select: '" << tokens[i] << "'" << std::endl;
            i++;
        }
        else {
            // Запятая - пропускаем
            i++;
        }
    }

    if (!found_from) {
        std::cout << "[PARSE SELECT] ERROR: No FROM clause found!" << std::endl;
        std::cout << "[PARSE SELECT] Available tokens after SELECT: ";
        for (size_t j = 1; j < tokens.size(); j++) {
            std::cout << "'" << tokens[j] << "' ";
        }
        std::cout << std::endl;
        return cmd;
    }

    // Теперь i указывает на имя таблицы (после FROM)
    if (i < tokens.size()) {
        cmd.table_name = tokens[i];
        std::cout << "[PARSE SELECT] Table name extracted: '" << cmd.table_name << "'" << std::endl;
        i++;
    }
    else {
        std::cout << "[PARSE SELECT] Error: No table name after FROM" << std::endl;
    }

    // WHERE условия (если есть)
    if (i < tokens.size() && to_lower(tokens[i]) == "where") {
        i++;
        std::cout << "[PARSE SELECT] Found WHERE clause" << std::endl;

        std::string current_column;
        std::string current_operator;

        while (i < tokens.size()) {
            std::string token = tokens[i];

            if (to_lower(token) == "and" || to_lower(token) == "or") {
                std::cout << "[PARSE SELECT] Found logical operator: " << token << std::endl;
                i++;
                continue;
            }

            if (current_column.empty()) {
                current_column = token;
                std::cout << "[PARSE SELECT] WHERE column: " << current_column << std::endl;
            }
            else if (current_operator.empty()) {
                current_operator = token;
                cmd.where_operator = token;
                std::cout << "[PARSE SELECT] WHERE operator: " << current_operator << std::endl;
            }
            else {
                std::string value = extract_value(token);
                cmd.where_conditions.push_back({ current_column, value });
                std::cout << "[PARSE SELECT] WHERE condition: " << current_column
                    << " " << current_operator << " " << value << std::endl;

                current_column.clear();
                current_operator.clear();
            }

            i++;
        }
    }

    std::cout << "[PARSE SELECT] Finished parsing successfully" << std::endl;
    return cmd;
}

SQLCommand SQLAdapter::parse_update(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE UPDATE] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::UPDATE;

    if (tokens.size() < 6) {
        return cmd;
    }

    cmd.table_name = tokens[1];
    std::cout << "[PARSE UPDATE] Table name: '" << cmd.table_name << "'" << std::endl;

    size_t i = 2;
    if (i < tokens.size() && to_lower(tokens[i]) == "set") {
        i++;
        std::cout << "[PARSE UPDATE] Parsing SET clause..." << std::endl;

        while (i < tokens.size() && to_lower(tokens[i]) != "where") {
            std::string column = tokens[i];
            i++;

            if (i < tokens.size() && tokens[i] == "=") {
                i++;
                if (i < tokens.size()) {
                    std::string value = extract_value(tokens[i]);
                    cmd.set_clauses.push_back({ column, value });
                    std::cout << "[PARSE UPDATE] SET " << column << " = " << value << std::endl;
                    i++;
                }
            }

            if (i < tokens.size() && tokens[i] == ",") {
                i++;
            }
        }

        if (i < tokens.size() && to_lower(tokens[i]) == "where") {
            i++;
            std::cout << "[PARSE UPDATE] Parsing WHERE clause..." << std::endl;

            if (i + 2 < tokens.size()) {
                std::string column = tokens[i];
                std::string op = tokens[i + 1];
                std::string value = extract_value(tokens[i + 2]);

                cmd.where_conditions.push_back({ column, value });
                cmd.where_operator = op;

                std::cout << "[PARSE UPDATE] WHERE " << column << " " << op << " " << value << std::endl;
            }
        }
    }

    return cmd;
}

SQLCommand SQLAdapter::parse_delete(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE DELETE] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::DELETE;

    if (tokens.size() < 3) {
        return cmd;
    }

    size_t i = 1;
    if (to_lower(tokens[i]) == "from") {
        i++;
    }

    if (i < tokens.size()) {
        cmd.table_name = tokens[i];
        std::cout << "[PARSE DELETE] Table name: '" << cmd.table_name << "'" << std::endl;
        i++;
    }

    if (i < tokens.size() && to_lower(tokens[i]) == "where") {
        i++;
        std::cout << "[PARSE DELETE] Parsing WHERE clause..." << std::endl;

        if (i + 2 < tokens.size()) {
            std::string column = tokens[i];
            std::string op = tokens[i + 1];
            std::string value = extract_value(tokens[i + 2]);

            cmd.where_conditions.push_back({ column, value });
            cmd.where_operator = op;

            std::cout << "[PARSE DELETE] WHERE " << column << " " << op << " " << value << std::endl;
        }
    }

    return cmd;
}

SQLCommand SQLAdapter::parse_create_index(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE CREATE INDEX] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::CREATE_INDEX;

    if (tokens.size() < 6) {
        std::cout << "[PARSE CREATE INDEX] Error: Not enough tokens" << std::endl;
        return cmd;
    }

    // Ищем токены с '(' и ')'
    std::string full_expr;
    for (size_t i = 3; i < tokens.size(); i++) {
        full_expr += tokens[i];
        if (tokens[i] == ")") break;
    }

    std::cout << "[PARSE CREATE INDEX] Full expression: '" << full_expr << "'" << std::endl;

    // Извлекаем имя таблицы и столбца
    size_t paren_start = full_expr.find('(');
    size_t paren_end = full_expr.find(')');

    if (paren_start != std::string::npos && paren_end != std::string::npos) {
        cmd.table_name = full_expr.substr(0, paren_start);
        cmd.index_column = full_expr.substr(paren_start + 1, paren_end - paren_start - 1);

        std::cout << "[PARSE CREATE INDEX] Table: '" << cmd.table_name
            << "', Column: '" << cmd.index_column << "'" << std::endl;
    }
    else {
        std::cout << "[PARSE CREATE INDEX] Error: Missing parentheses" << std::endl;
    }

    return cmd;
}

SQLCommand SQLAdapter::parse_drop_index(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE DROP INDEX] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::DROP_INDEX;

    if (tokens.size() < 6) {
        std::cout << "[PARSE DROP INDEX] Error: Not enough tokens" << std::endl;
        return cmd;
    }

    // Ищем токены с '(' и ')'
    std::string full_expr;
    for (size_t i = 3; i < tokens.size(); i++) {
        full_expr += tokens[i];
        if (tokens[i] == ")") break;
    }

    std::cout << "[PARSE DROP INDEX] Full expression: '" << full_expr << "'" << std::endl;

    // Извлекаем имя таблицы и столбца
    size_t paren_start = full_expr.find('(');
    size_t paren_end = full_expr.find(')');

    if (paren_start != std::string::npos && paren_end != std::string::npos) {
        cmd.table_name = full_expr.substr(0, paren_start);
        cmd.index_column = full_expr.substr(paren_start + 1, paren_end - paren_start - 1);

        std::cout << "[PARSE DROP INDEX] Table: '" << cmd.table_name
            << "', Column: '" << cmd.index_column << "'" << std::endl;
    }
    else {
        std::cout << "[PARSE DROP INDEX] Error: Missing parentheses" << std::endl;
    }

    return cmd;
}

SQLCommand SQLAdapter::parse_show_tables(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE SHOW TABLES] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::SHOW_TABLES;
    return cmd;
}

SQLCommand SQLAdapter::parse_describe(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE DESCRIBE] Starting" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::DESCRIBE_TABLE;

    if (tokens.size() >= 2) {
        cmd.table_name = tokens[1];
        std::cout << "[PARSE DESCRIBE] Table name: '" << cmd.table_name << "'" << std::endl;
    }

    return cmd;
}

SQLCommand SQLAdapter::parse_join(const std::vector<std::string>& tokens) {
    std::cout << "[PARSE JOIN] Starting with " << tokens.size() << " tokens" << std::endl;

    SQLCommand cmd;
    cmd.type = SQLCommand::JOIN;

    // Определяем тип JOIN по умолчанию
    cmd.join_type = "INNER";

    // Ищем префиксы JOIN (проверяем все токены)
    for (size_t i = 0; i < tokens.size(); i++) {
        std::string token_lower = to_lower(tokens[i]);

        if (token_lower == "inner" && i + 1 < tokens.size() && to_lower(tokens[i + 1]) == "join") {
            cmd.join_type = "INNER";
            std::cout << "[PARSE JOIN] Found INNER JOIN at position " << i << std::endl;
            break;
        }
        else if (token_lower == "left" && i + 1 < tokens.size() && to_lower(tokens[i + 1]) == "join") {
            cmd.join_type = "LEFT";
            std::cout << "[PARSE JOIN] Found LEFT JOIN at position " << i << std::endl;
            break;
        }
        else if (token_lower == "right" && i + 1 < tokens.size() && to_lower(tokens[i + 1]) == "join") {
            cmd.join_type = "RIGHT";
            std::cout << "[PARSE JOIN] Found RIGHT JOIN at position " << i << std::endl;
            break;
        }
        else if (token_lower == "join") {
            // Просто JOIN без префикса означает INNER JOIN
            cmd.join_type = "INNER";
            std::cout << "[PARSE JOIN] Found plain JOIN at position " << i << " (defaults to INNER)" << std::endl;
            break;
        }
    }

    std::cout << "[PARSE JOIN] Join type: " << cmd.join_type << std::endl;

    // Ищем FROM
    size_t from_pos = 0;
    for (size_t i = 0; i < tokens.size(); i++) {
        if (to_lower(tokens[i]) == "from") {
            from_pos = i;
            std::cout << "[PARSE JOIN] Found FROM at position " << i << std::endl;
            break;
        }
    }

    if (from_pos == 0 || from_pos + 1 >= tokens.size()) {
        std::cout << "[PARSE JOIN] ERROR: No FROM clause or no table after FROM" << std::endl;
        cmd.type = SQLCommand::UNKNOWN;
        return cmd;
    }

    // Первая таблица (после FROM)
    cmd.table_name = tokens[from_pos + 1];
    std::cout << "[PARSE JOIN] First table: '" << cmd.table_name << "'" << std::endl;

    // Ищем позицию JOIN ключевого слова
    size_t join_keyword_pos = 0;
    for (size_t i = from_pos + 2; i < tokens.size(); i++) {
        std::string token_lower = to_lower(tokens[i]);

        // Если это JOIN или префикс JOIN
        if (token_lower == "join") {
            join_keyword_pos = i;
            std::cout << "[PARSE JOIN] Found JOIN keyword at position " << i << std::endl;
            break;
        }
        // Проверяем, если это INNER/LEFT/RIGHT, а следующий токен JOIN
        else if ((token_lower == "inner" || token_lower == "left" || token_lower == "right")
            && i + 1 < tokens.size() && to_lower(tokens[i + 1]) == "join") {
            join_keyword_pos = i + 1; // Позиция токена "JOIN"
            std::cout << "[PARSE JOIN] Found " << token_lower << " JOIN at position " << i << std::endl;
            break;
        }
    }

    if (join_keyword_pos == 0) {
        std::cout << "[PARSE JOIN] ERROR: No JOIN found" << std::endl;
        cmd.type = SQLCommand::UNKNOWN;
        return cmd;
    }

    // Вторая таблица - токен после JOIN (или после префикса+JOIN)
    if (join_keyword_pos + 1 < tokens.size()) {
        cmd.join_table = tokens[join_keyword_pos + 1];
        std::cout << "[PARSE JOIN] Second table: '" << cmd.join_table << "'" << std::endl;
    }
    else {
        std::cout << "[PARSE JOIN] ERROR: No second table after JOIN" << std::endl;
        cmd.type = SQLCommand::UNKNOWN;
        return cmd;
    }

    // Ищем ON условие (начинаем поиск после второй таблицы)
    size_t on_pos = 0;
    bool found_on = false;

    for (size_t i = join_keyword_pos + 2; i < tokens.size(); i++) {
        if (to_lower(tokens[i]) == "on") {
            found_on = true;
            on_pos = i;
            std::cout << "[PARSE JOIN] Found ON at position " << i << std::endl;
            break;
        }
    }

    if (!found_on) {
        std::cout << "[PARSE JOIN] ERROR: No ON condition found" << std::endl;
        cmd.type = SQLCommand::UNKNOWN;
        return cmd;
    }

    // Парсим условие ON (ожидаем формат: left_column operator right_column)
    if (on_pos + 3 < tokens.size()) {
        cmd.join_on_left = tokens[on_pos + 1];
        std::string operator_token = tokens[on_pos + 2];
        cmd.join_on_right = tokens[on_pos + 3];

        std::cout << "[PARSE JOIN] ON condition: " << cmd.join_on_left
            << " " << operator_token << " " << cmd.join_on_right << std::endl;

        // Проверяем дополнительные условия после ON (WHERE)
        size_t current_pos = on_pos + 4;

        // Ищем WHERE
        while (current_pos < tokens.size()) {
            if (to_lower(tokens[current_pos]) == "where") {
                current_pos++; // Пропускаем WHERE

                // Парсим WHERE условие (должно быть: column operator value)
                if (current_pos + 2 < tokens.size()) {
                    std::string where_column = tokens[current_pos];
                    std::string where_operator = tokens[current_pos + 1];
                    std::string where_value = extract_value(tokens[current_pos + 2]);

                    // Сохраняем WHERE условие
                    cmd.where_conditions.push_back({ where_column, where_value });
                    cmd.where_operator = where_operator;

                    std::cout << "[PARSE JOIN] Found WHERE condition: "
                        << where_column << " " << where_operator << " "
                        << where_value << std::endl;
                }
                break;
            }
            current_pos++;
        }
    }
    else {
        std::cout << "[PARSE JOIN] ERROR: Incomplete ON condition" << std::endl;
        cmd.type = SQLCommand::UNKNOWN;
        return cmd;
    }

    // Парсим список столбцов для SELECT (первые несколько токенов после SELECT до FROM)
    for (size_t i = 1; i < from_pos; i++) {
        if (tokens[i] == "*") {
            cmd.select_columns.clear();
            cmd.select_columns.push_back("*");
            std::cout << "[PARSE JOIN] Using SELECT *" << std::endl;
            break;
        }
        else if (tokens[i] != ",") {
            cmd.select_columns.push_back(tokens[i]);
            std::cout << "[PARSE JOIN] Added column to select: '" << tokens[i] << "'" << std::endl;
        }
    }

    // Если не указаны столбцы, используем *
    if (cmd.select_columns.empty()) {
        cmd.select_columns.push_back("*");
        std::cout << "[PARSE JOIN] No columns specified, defaulting to SELECT *" << std::endl;
    }

    std::cout << "[PARSE JOIN] Successfully parsed JOIN command" << std::endl;
    return cmd;
}

std::string SQLAdapter::extract_value(const std::string& token) {
    std::cout << "[EXTRACT VALUE] Extracting from: '" << token << "'" << std::endl;

    if (token.empty()) {
        std::cout << "[EXTRACT VALUE] Token is empty" << std::endl;
        return "";
    }

    // Удаляем кавычки
    if (token.length() >= 2) {
        if (token.front() == '\'' && token.back() == '\'') {
            std::string result = token.substr(1, token.length() - 2);
            std::cout << "[EXTRACT VALUE] Removed single quotes, result: '" << result << "'" << std::endl;
            return result;
        }

        if (token.front() == '"' && token.back() == '"') {
            std::string result = token.substr(1, token.length() - 2);
            std::cout << "[EXTRACT VALUE] Removed double quotes, result: '" << result << "'" << std::endl;
            return result;
        }
    }

    std::cout << "[EXTRACT VALUE] No quotes to remove, returning: '" << token << "'" << std::endl;
    return token;
}

void SQLAdapter::execute_create_table(const SQLCommand& cmd) {
    std::cout << "[EXEC CREATE TABLE] Starting for table: '" << cmd.table_name << "'" << std::endl;

    if (cmd.table_name.empty() || cmd.columns.empty()) {
        std::cout << "[EXEC CREATE TABLE] Error: Invalid syntax" << std::endl;
        std::cout << "Invalid CREATE TABLE syntax" << std::endl;
        return;
    }

    std::cout << "[EXEC CREATE TABLE] Creating schema with " << cmd.columns.size() << " columns" << std::endl;

    Schema schema;
    for (const auto& col : cmd.columns) {
        std::string col_name = col.first;
        std::string col_type = to_lower(col.second);

        std::cout << "[EXEC CREATE TABLE] Processing column: " << col_name << " -> " << col_type << std::endl;

        if (col_type.find("varchar") != std::string::npos) {
            size_t start = col_type.find('(');
            size_t end = col_type.find(')');
            if (start != std::string::npos && end != std::string::npos) {
                try {
                    int size = std::stoi(col_type.substr(start + 1, end - start - 1));
                    schema.add_column_varchar(col_name, size);
                    std::cout << "[EXEC CREATE TABLE] Added VARCHAR(" << size << ")" << std::endl;
                }
                catch (...) {
                    schema.add_column_varchar(col_name, 255);
                    std::cout << "[EXEC CREATE TABLE] Added VARCHAR(255) (default)" << std::endl;
                }
            }
            else {
                schema.add_column_varchar(col_name, 255);
                std::cout << "[EXEC CREATE TABLE] Added VARCHAR(255) (no size)" << std::endl;
            }
        }
        else if (col_type == "integer" || col_type == "int") {
            schema.add_column(col_name, DataType::INTEGER);
            std::cout << "[EXEC CREATE TABLE] Added INTEGER" << std::endl;
        }
        else if (col_type == "double" || col_type == "float") {
            schema.add_column(col_name, DataType::DOUBLE);
            std::cout << "[EXEC CREATE TABLE] Added DOUBLE" << std::endl;
        }
        else if (col_type == "boolean" || col_type == "bool") {
            schema.add_column(col_name, DataType::BOOLEAN);
            std::cout << "[EXEC CREATE TABLE] Added BOOLEAN" << std::endl;
        }
        else {
            std::cout << "[EXEC CREATE TABLE] Unknown data type: " << col_type << std::endl;
            std::cout << "Unknown data type: " << col_type << std::endl;
        }
    }

    try {
        std::cout << "[EXEC CREATE TABLE] Calling db.create_table('" << cmd.table_name << "', schema)" << std::endl;
        db.create_table(cmd.table_name, schema);
        std::cout << "Table '" << cmd.table_name << "' created successfully" << std::endl;
    }
    catch (const std::exception& e) {
        std::cout << "[EXEC CREATE TABLE] Error: " << e.what() << std::endl;
        std::cout << "Error creating table: " << e.what() << std::endl;
    }
}

void SQLAdapter::execute_drop_table(const SQLCommand& cmd) {
    std::cout << "[EXEC DROP TABLE] Starting for table: '" << cmd.table_name << "'" << std::endl;

    if (cmd.table_name.empty()) {
        std::cout << "[EXEC DROP TABLE] Error: Table name empty" << std::endl;
        std::cout << "Error: Table name not specified" << std::endl;
        return;
    }

    std::cout << "[EXEC DROP TABLE] Calling db.drop_table('" << cmd.table_name << "')" << std::endl;
    bool success = db.drop_table(cmd.table_name);

    if (success) {
        std::cout << "Table '" << cmd.table_name << "' dropped successfully" << std::endl;
    }
    else {
        std::cout << "Failed to drop table '" << cmd.table_name << "'" << std::endl;
    }
}

void SQLAdapter::execute_insert(const SQLCommand& cmd) {
    std::cout << "[EXEC INSERT] Starting for table: '" << cmd.table_name << "'" << std::endl;
    std::cout << "[EXEC INSERT] Number of values: " << cmd.values.size() << std::endl;

    auto table = db.get_table(cmd.table_name);
    if (!table) {
        std::cout << "[EXEC INSERT] ERROR: Table not found: '" << cmd.table_name << "'" << std::endl;
        std::cout << "Table '" << cmd.table_name << "' not found" << std::endl;
        return;
    }

    std::cout << "[EXEC INSERT] Table found, creating row..." << std::endl;

    // Получаем схему таблицы
    const Schema& schema = table->get_schema();

    // Создаем строку с использованием конструктора Row, принимающего указатель на схему
    Row row(&schema);

    // Если имена столбцов не указаны
    if (cmd.values.empty() || cmd.values[0].first.empty()) {
        std::cout << "[EXEC INSERT] No column names specified, using schema order" << std::endl;
        size_t col_index = 0;

        for (const auto& col : schema) {
            if (col_index < cmd.values.size()) {
                std::string str_value = cmd.values[col_index].second;

                std::cout << "[EXEC INSERT] Setting column " << col.name << " = " << str_value << std::endl;

                try {
                    switch (col.type) {
                    case DataType::INTEGER:
                        row.set_int(col.name, std::stoi(str_value));
                        break;
                    case DataType::DOUBLE:
                        row.set_double(col.name, std::stod(str_value));
                        break;
                    case DataType::BOOLEAN:
                        row.set_bool(col.name, str_value == "true" || str_value == "1");
                        break;
                    case DataType::VARCHAR:
                        row.set_string(col.name, str_value);
                        break;
                    }
                }
                catch (const std::exception& e) {
                    std::cout << "[EXEC INSERT] Error setting " << col.name << ": " << e.what() << std::endl;
                }
                col_index++;
            }
        }
    }
    else {
        // Имена столбцов указаны
        std::cout << "[EXEC INSERT] Column names specified" << std::endl;
        for (const auto& val : cmd.values) {
            std::string col_name = val.first;
            std::string str_value = val.second;

            std::cout << "[EXEC INSERT] Setting " << col_name << " = " << str_value << std::endl;

            const Column* col = schema.get_column(col_name);
            if (!col) {
                std::cout << "[EXEC INSERT] Column not found: " << col_name << std::endl;
                continue;
            }

            try {
                switch (col->type) {
                case DataType::INTEGER:
                    row.set_int(col_name, std::stoi(str_value));
                    break;
                case DataType::DOUBLE:
                    row.set_double(col_name, std::stod(str_value));
                    break;
                case DataType::BOOLEAN:
                    row.set_bool(col_name, str_value == "true" || str_value == "1");
                    break;
                case DataType::VARCHAR:
                    row.set_string(col_name, str_value);
                    break;
                }
            }
            catch (const std::exception& e) {
                std::cout << "[EXEC INSERT] Error: " << e.what() << std::endl;
            }
        }
    }

    std::cout << "[EXEC INSERT] Inserting row into table..." << std::endl;
    table->insert(row);
    std::cout << "1 row inserted" << std::endl;
}

void SQLAdapter::execute_select(const SQLCommand& cmd) {
    std::cout << "[EXEC SELECT] =========================================" << std::endl;
    std::cout << "[EXEC SELECT] STARTING SELECT on table: '" << cmd.table_name << "'" << std::endl;

    std::string table_name_cleaned = trim(cmd.table_name);

    if (table_name_cleaned.empty()) {
        std::cout << "[EXEC SELECT] ERROR: Table name is empty after cleaning!" << std::endl;
        std::cout << "Table '' not found" << std::endl;
        return;
    }

    // Удаляем возможные кавычки
    if (table_name_cleaned.length() >= 2 &&
        ((table_name_cleaned.front() == '\'' && table_name_cleaned.back() == '\'') ||
            (table_name_cleaned.front() == '"' && table_name_cleaned.back() == '"'))) {
        table_name_cleaned = table_name_cleaned.substr(1, table_name_cleaned.length() - 2);
    }

    auto table = db.get_table(table_name_cleaned);

    if (!table) {
        std::cout << "Table '" << table_name_cleaned << "' not found" << std::endl;
        return;
    }

    // Создаем условие WHERE если есть
    std::function<bool(const Row&)> condition = nullptr;

    if (!cmd.where_conditions.empty()) {
        condition = [&cmd](const Row& row) -> bool {
            for (const auto& where : cmd.where_conditions) {
                std::string col_name = where.first;
                std::string expected_value = where.second;
                std::string op = cmd.where_operator;

                try {
                    const Column* col = row.get_schema()->get_column(col_name);
                    if (!col) {
                        return false;
                    }

                    bool condition_met = false;

                    switch (col->type) {
                    case DataType::INTEGER: {
                        int actual = row.get_int(col_name);
                        int expected = std::stoi(expected_value);

                        if (op == "=") condition_met = (actual == expected);
                        else if (op == ">") condition_met = (actual > expected);
                        else if (op == "<") condition_met = (actual < expected);
                        else if (op == ">=") condition_met = (actual >= expected);
                        else if (op == "<=") condition_met = (actual <= expected);
                        else if (op == "!=") condition_met = (actual != expected);
                        break;
                    }
                    case DataType::DOUBLE: {
                        double actual = row.get_double(col_name);
                        double expected = std::stod(expected_value);

                        if (op == "=") condition_met = (std::abs(actual - expected) < 0.0001);
                        else if (op == ">") condition_met = (actual > expected);
                        else if (op == "<") condition_met = (actual < expected);
                        else if (op == ">=") condition_met = (actual >= expected);
                        else if (op == "<=") condition_met = (actual <= expected);
                        break;
                    }
                    case DataType::BOOLEAN: {
                        bool actual = row.get_bool(col_name);
                        bool expected = (expected_value == "true" || expected_value == "1");
                        condition_met = (actual == expected);
                        break;
                    }
                    case DataType::VARCHAR: {
                        std::string actual = row.get_string(col_name);

                        if (op == "=") condition_met = (actual == expected_value);
                        else if (op == "!=") condition_met = (actual != expected_value);
                        else if (op == "LIKE") {
                            if (expected_value.find('%') != std::string::npos) {
                                std::string pattern = expected_value;
                                if (pattern.front() == '%' && pattern.back() == '%') {
                                    std::string search = pattern.substr(1, pattern.length() - 2);
                                    condition_met = (actual.find(search) != std::string::npos);
                                }
                                else if (pattern.front() == '%') {
                                    std::string search = pattern.substr(1);
                                    condition_met = (actual.find(search) != std::string::npos);
                                }
                                else if (pattern.back() == '%') {
                                    std::string search = pattern.substr(0, pattern.length() - 1);
                                    condition_met = (actual.find(search) != std::string::npos);
                                }
                            }
                            else {
                                condition_met = (actual == expected_value);
                            }
                        }
                        break;
                    }
                    }

                    if (!condition_met) {
                        return false;
                    }
                }
                catch (...) {
                    return false;
                }
            }
            return true;
            };
    }

    auto rows = table->select(condition);

    if (rows.empty()) {
        std::cout << "0 rows selected" << std::endl;
        return;
    }

    // Определяем какие столбцы выводить
    std::vector<std::string> columns_to_show;
    const Schema& schema = table->get_schema();

    if (cmd.select_columns.empty() ||
        (cmd.select_columns.size() == 1 && cmd.select_columns[0] == "*")) {
        for (const auto& col : schema) {
            columns_to_show.push_back(col.name);
        }
    }
    else {
        columns_to_show = cmd.select_columns;
    }

    // Выводим результат
    std::cout << "\n";
    for (const auto& col : columns_to_show) {
        std::cout << std::setw(20) << std::left << col << " | ";
    }
    std::cout << "\n";
    std::cout << std::string(columns_to_show.size() * 22, '-') << "\n";

    int count = 0;
    for (const auto& row : rows) {
        if (count++ >= 50) {
            std::cout << "... (" << (rows.size() - 50) << " more rows)" << std::endl;
            break;
        }

        for (const auto& col_name : columns_to_show) {
            const Column* col = schema.get_column(col_name);
            if (!col) {
                std::cout << std::setw(20) << "NULL" << " | ";
                continue;
            }

            try {
                switch (col->type) {
                case DataType::INTEGER:
                    std::cout << std::setw(20) << row.get_int(col_name) << " | ";
                    break;
                case DataType::DOUBLE:
                    std::cout << std::setw(20) << std::fixed << std::setprecision(2)
                        << row.get_double(col_name) << " | ";
                    break;
                case DataType::BOOLEAN:
                    std::cout << std::setw(20) << (row.get_bool(col_name) ? "true" : "false") << " | ";
                    break;
                case DataType::VARCHAR:
                    std::cout << std::setw(20) << row.get_string(col_name) << " | ";
                    break;
                }
            }
            catch (...) {
                std::cout << std::setw(20) << "ERROR" << " | ";
            }
        }
        std::cout << "\n";
    }

    std::cout << "\n" << rows.size() << " rows selected" << std::endl;
}

void SQLAdapter::execute_update(const SQLCommand& cmd) {
    std::cout << "[EXEC UPDATE] Starting for table: '" << cmd.table_name << "'" << std::endl;

    auto table = db.get_table(cmd.table_name);
    if (!table) {
        std::cout << "Table '" << cmd.table_name << "' not found" << std::endl;
        return;
    }

    if (cmd.set_clauses.empty()) {
        std::cout << "No SET clause in UPDATE" << std::endl;
        return;
    }

    // Создаем условие WHERE если есть
    std::function<bool(const Row&)> condition = nullptr;

    if (!cmd.where_conditions.empty()) {
        condition = [&cmd](const Row& row) -> bool {
            const auto& where = cmd.where_conditions[0];
            std::string col_name = where.first;
            std::string expected_value = where.second;
            std::string op = cmd.where_operator;

            try {
                const Column* col = row.get_schema()->get_column(col_name);
                if (!col) return false;

                switch (col->type) {
                case DataType::INTEGER: {
                    int actual = row.get_int(col_name);
                    int expected = std::stoi(expected_value);

                    if (op == "=") return actual == expected;
                    else if (op == ">") return actual > expected;
                    else if (op == "<") return actual < expected;
                    else if (op == ">=") return actual >= expected;
                    else if (op == "<=") return actual <= expected;
                    else if (op == "!=") return actual != expected;
                    break;
                }
                case DataType::DOUBLE: {
                    double actual = row.get_double(col_name);
                    double expected = std::stod(expected_value);

                    if (op == "=") return std::abs(actual - expected) < 0.0001;
                    else if (op == ">") return actual > expected;
                    else if (op == "<") return actual < expected;
                    else if (op == ">=") return actual >= expected;
                    else if (op == "<=") return actual <= expected;
                    break;
                }
                case DataType::BOOLEAN: {
                    bool actual = row.get_bool(col_name);
                    bool expected = (expected_value == "true" || expected_value == "1");
                    return actual == expected;
                }
                case DataType::VARCHAR: {
                    std::string actual = row.get_string(col_name);

                    if (op == "=") return actual == expected_value;
                    else if (op == "!=") return actual != expected_value;
                    break;
                }
                }
            }
            catch (...) {
                return false;
            }

            return false;
            };
    }

    // Создаем функцию обновления
    std::function<void(Row&)> updater = [&cmd](Row& row) {
        for (const auto& set_clause : cmd.set_clauses) {
            std::string col_name = set_clause.first;
            std::string new_value = set_clause.second;

            const Column* col = row.get_schema()->get_column(col_name);
            if (!col) continue;

            try {
                switch (col->type) {
                case DataType::INTEGER:
                    row.set_int(col_name, std::stoi(new_value));
                    break;
                case DataType::DOUBLE:
                    row.set_double(col_name, std::stod(new_value));
                    break;
                case DataType::BOOLEAN:
                    row.set_bool(col_name, new_value == "true" || new_value == "1");
                    break;
                case DataType::VARCHAR:
                    row.set_string(col_name, new_value);
                    break;
                }
            }
            catch (const std::exception& e) {
                std::cout << "[EXEC UPDATE] Error updating column " << col_name
                    << ": " << e.what() << std::endl;
            }
        }
        };

    size_t updated = table->update(condition, updater);
    std::cout << updated << " rows updated" << std::endl;
}

void SQLAdapter::execute_delete(const SQLCommand& cmd) {
    std::cout << "[EXEC DELETE] Starting for table: '" << cmd.table_name << "'" << std::endl;

    auto table = db.get_table(cmd.table_name);
    if (!table) {
        std::cout << "Table '" << cmd.table_name << "' not found" << std::endl;
        return;
    }

    if (cmd.where_conditions.empty()) {
        // DELETE без WHERE - удаляем все строки
        size_t deleted = table->delete_rows([](const Row&) { return true; });
        std::cout << deleted << " rows deleted" << std::endl;
        return;
    }

    // DELETE с WHERE условием
    auto condition = [&cmd](const Row& row) -> bool {
        const auto& where = cmd.where_conditions[0];
        std::string col_name = where.first;
        std::string expected_value = where.second;
        std::string op = cmd.where_operator;

        try {
            const Column* col = row.get_schema()->get_column(col_name);
            if (!col) return false;

            switch (col->type) {
            case DataType::INTEGER: {
                int actual = row.get_int(col_name);
                int expected = std::stoi(expected_value);

                if (op == "=") return actual == expected;
                else if (op == ">") return actual > expected;
                else if (op == "<") return actual < expected;
                else if (op == ">=") return actual >= expected;
                else if (op == "<=") return actual <= expected;
                else if (op == "!=") return actual != expected;
                break;
            }
            case DataType::DOUBLE: {
                double actual = row.get_double(col_name);
                double expected = std::stod(expected_value);

                if (op == "=") return std::abs(actual - expected) < 0.0001;
                else if (op == ">") return actual > expected;
                else if (op == "<") return actual < expected;
                else if (op == ">=") return actual >= expected;
                else if (op == "<=") return actual <= expected;
                break;
            }
            case DataType::BOOLEAN: {
                bool actual = row.get_bool(col_name);
                bool expected = (expected_value == "true" || expected_value == "1");
                return actual == expected;
            }
            case DataType::VARCHAR: {
                std::string actual = row.get_string(col_name);

                if (op == "=") return actual == expected_value;
                else if (op == "!=") return actual != expected_value;
                break;
            }
            }
        }
        catch (...) {
            return false;
        }

        return false;
        };

    size_t deleted = table->delete_rows(condition);
    std::cout << deleted << " rows deleted" << std::endl;
}

void SQLAdapter::execute_create_index(const SQLCommand& cmd) {
    std::cout << "[EXEC CREATE INDEX] Starting for table: '" << cmd.table_name
        << "', column: '" << cmd.index_column << "'" << std::endl;

    auto table = db.get_table(cmd.table_name);
    if (!table) {
        std::cout << "Table '" << cmd.table_name << "' not found" << std::endl;
        return;
    }

    if (cmd.index_column.empty()) {
        std::cout << "No column specified for index" << std::endl;
        return;
    }

    bool success = table->create_index(cmd.index_column);
    if (success) {
        std::cout << "Index created on column '" << cmd.index_column << "'" << std::endl;
    }
    else {
        std::cout << "Failed to create index" << std::endl;
    }
}

void SQLAdapter::execute_drop_index(const SQLCommand& cmd) {
    std::cout << "[EXEC DROP INDEX] Starting for table: '" << cmd.table_name
        << "', column: '" << cmd.index_column << "'" << std::endl;

    auto table = db.get_table(cmd.table_name);
    if (!table) {
        std::cout << "Table '" << cmd.table_name << "' not found" << std::endl;
        return;
    }

    if (cmd.index_column.empty()) {
        std::cout << "No column specified for index drop" << std::endl;
        return;
    }

    bool success = table->drop_index(cmd.index_column);
    if (success) {
        std::cout << "Index on column '" << cmd.index_column << "' dropped successfully" << std::endl;
    }
    else {
        std::cout << "Failed to drop index" << std::endl;
    }
}

void SQLAdapter::execute_show_tables(const SQLCommand& cmd) {
    std::cout << "[EXEC SHOW TABLES] Starting" << std::endl;

    std::vector<std::string> table_names;
    // Базовая реализация SHOW TABLES
    std::cout << "\n=== TABLES IN DATABASE ===\n";
    if (table_names.empty()) {
        std::cout << "No tables in database\n";
    }
    else {
        for (const auto& name : table_names) {
            std::cout << " - " << name << "\n";
        }
    }
    //std::cout << "(SHOW TABLES - placeholder implementation)\n";
    std::cout << "===========================\n";
}

void SQLAdapter::execute_describe_table(const SQLCommand& cmd) {
    std::cout << "[EXEC DESCRIBE] Starting for table: '" << cmd.table_name << "'" << std::endl;

    auto table = db.get_table(cmd.table_name);
    if (!table) {
        std::cout << "Table '" << cmd.table_name << "' not found" << std::endl;
        return;
    }

    const Schema& schema = table->get_schema();

    std::cout << "\nTable: " << cmd.table_name << "\n";
    std::cout << std::string(50, '=') << "\n";
    std::cout << std::setw(20) << std::left << "Column Name"
        << std::setw(15) << "Type"
        << std::setw(10) << "Size"
        << std::setw(10) << "Offset" << "\n";
    std::cout << std::string(50, '-') << "\n";

    for (const auto& col : schema) {
        std::cout << std::setw(20) << std::left << col.name;

        switch (col.type) {
        case DataType::INTEGER:
            std::cout << std::setw(15) << "INTEGER"; break;
        case DataType::DOUBLE:
            std::cout << std::setw(15) << "DOUBLE"; break;
        case DataType::BOOLEAN:
            std::cout << std::setw(15) << "BOOLEAN"; break;
        case DataType::VARCHAR:
            std::cout << std::setw(15) << "VARCHAR"; break;
        }

        std::cout << std::setw(10) << col.size
            << std::setw(10) << col.offset << "\n";
    }

    std::cout << "\nTotal row size: " << schema.get_row_size() << " bytes\n";
    std::cout << "Row count: " << "(row count not available)" << "\n";
}

// Вспомогательные методы для JOIN

std::string SQLAdapter::extract_column_name(const std::string& qualified_name) {
    std::cout << "[EXTRACT COLUMN NAME] From: '" << qualified_name << "'" << std::endl;

    if (qualified_name.empty()) {
        return "";
    }

    size_t dot_pos = qualified_name.find('.');
    if (dot_pos != std::string::npos) {
        std::string result = qualified_name.substr(dot_pos + 1);
        std::cout << "[EXTRACT COLUMN NAME] Extracted: '" << result << "'" << std::endl;

        // Удаляем возможные кавычки
        if (result.length() >= 2 &&
            ((result.front() == '\'' && result.back() == '\'') ||
                (result.front() == '"' && result.back() == '"'))) {
            result = result.substr(1, result.length() - 2);
            std::cout << "[EXTRACT COLUMN NAME] Removed quotes: '" << result << "'" << std::endl;
        }

        return result;
    }

    std::cout << "[EXTRACT COLUMN NAME] No dot found, returning: '" << qualified_name << "'" << std::endl;

    // Удаляем возможные кавычки
    if (qualified_name.length() >= 2 &&
        ((qualified_name.front() == '\'' && qualified_name.back() == '\'') ||
            (qualified_name.front() == '"' && qualified_name.back() == '"'))) {
        std::string result = qualified_name.substr(1, qualified_name.length() - 2);
        std::cout << "[EXTRACT COLUMN NAME] Removed quotes from simple name: '" << result << "'" << std::endl;
        return result;
    }

    return qualified_name;
}

Row SQLAdapter::create_null_row(const Schema& schema) {
    // Создаем строку с использованием конструктора Row, принимающего указатель на схему
    Row row(&schema);

    for (const auto& col : schema) {
        try {
            switch (col.type) {
            case DataType::INTEGER:
                row.set_int(col.name, 0); // NULL как 0
                break;
            case DataType::DOUBLE:
                row.set_double(col.name, 0.0); // NULL как 0.0
                break;
            case DataType::VARCHAR:
                row.set_string(col.name, "NULL"); // NULL как "NULL"
                break;
            case DataType::BOOLEAN:
                row.set_bool(col.name, false); // NULL как false
                break;
            }
        }
        catch (...) {
            // Игнорируем ошибки
        }
    }

    return row;
}

bool SQLAdapter::rows_match(
    const Row& row1,
    const Row& row2,
    const std::string& col1_name,
    const std::string& col2_name) {

    try {
        const Column* col1 = row1.get_schema()->get_column(col1_name);
        const Column* col2 = row2.get_schema()->get_column(col2_name);

        if (!col1 || !col2) {
            return false;
        }

        // Проверяем совместимость типов
        if (col1->type != col2->type) {
            return false;
        }

        // Сравниваем значения в зависимости от типа
        switch (col1->type) {
        case DataType::INTEGER: {
            int val1 = row1.get_int(col1_name);
            int val2 = row2.get_int(col2_name);
            return val1 == val2;
        }
        case DataType::DOUBLE: {
            double val1 = row1.get_double(col1_name);
            double val2 = row2.get_double(col2_name);
            return std::abs(val1 - val2) < 0.0001;
        }
        case DataType::VARCHAR: {
            std::string val1 = row1.get_string(col1_name);
            std::string val2 = row2.get_string(col2_name);
            return val1 == val2;
        }
        case DataType::BOOLEAN: {
            bool val1 = row1.get_bool(col1_name);
            bool val2 = row2.get_bool(col2_name);
            return val1 == val2;
        }
        default:
            return false;
        }
    }
    catch (const std::exception& e) {
        std::cout << "[ROWS MATCH] Error: " << e.what() << std::endl;
        return false;
    }
}

std::vector<std::pair<Row, Row>> SQLAdapter::perform_inner_join(
    const SQLCommand& cmd,
    std::shared_ptr<Table> table1,
    std::shared_ptr<Table> table2) {

    std::cout << "[PERFORM INNER JOIN] Starting" << std::endl;

    auto rows1 = table1->select();
    auto rows2 = table2->select();

    std::string join_col1 = extract_column_name(cmd.join_on_left);
    std::string join_col2 = extract_column_name(cmd.join_on_right);

    std::vector<std::pair<Row, Row>> joined_rows;

    // Nested-loop join
    for (const auto& row1 : rows1) {
        for (const auto& row2 : rows2) {
            if (rows_match(row1, row2, join_col1, join_col2)) {
                joined_rows.push_back({ row1, row2 });
            }
        }
    }

    std::cout << "[PERFORM INNER JOIN] Found " << joined_rows.size() << " matching rows" << std::endl;
    return joined_rows;
}

std::vector<std::pair<Row, Row>> SQLAdapter::perform_left_join(
    const SQLCommand& cmd,
    std::shared_ptr<Table> table1,
    std::shared_ptr<Table> table2) {

    std::cout << "[PERFORM LEFT JOIN] Starting" << std::endl;

    auto rows1 = table1->select(); // Левая таблица
    auto rows2 = table2->select(); // Правая таблица

    std::string join_col1 = extract_column_name(cmd.join_on_left);
    std::string join_col2 = extract_column_name(cmd.join_on_right);

    std::vector<std::pair<Row, Row>> joined_rows;
    const Schema& schema2 = table2->get_schema();

    for (const auto& row1 : rows1) {
        bool matched = false;

        // Ищем совпадения в правой таблице
        for (const auto& row2 : rows2) {
            if (rows_match(row1, row2, join_col1, join_col2)) {
                joined_rows.push_back({ row1, row2 });
                matched = true;
            }
        }

        // Если совпадений нет, добавляем строку с NULL значениями из правой таблицы
        if (!matched) {
            Row null_row = create_null_row(schema2);
            joined_rows.push_back({ row1, null_row });
        }
    }

    std::cout << "[PERFORM LEFT JOIN] Result: " << joined_rows.size() << " rows" << std::endl;
    return joined_rows;
}

std::vector<std::pair<Row, Row>> SQLAdapter::perform_right_join(
    const SQLCommand& cmd,
    std::shared_ptr<Table> table1,
    std::shared_ptr<Table> table2) {

    std::cout << "[PERFORM RIGHT JOIN] Starting" << std::endl;

    // RIGHT JOIN можно реализовать как обратный LEFT JOIN
    auto rows1 = table1->select();
    auto rows2 = table2->select();

    std::string join_col1 = extract_column_name(cmd.join_on_left);
    std::string join_col2 = extract_column_name(cmd.join_on_right);

    std::vector<std::pair<Row, Row>> joined_rows;
    const Schema& schema1 = table1->get_schema();

    for (const auto& row2 : rows2) {
        bool matched = false;

        // Ищем совпадения в левой таблице
        for (const auto& row1 : rows1) {
            if (rows_match(row1, row2, join_col1, join_col2)) {
                joined_rows.push_back({ row1, row2 });
                matched = true;
            }
        }

        // Если совпадений нет, добавляем строку с NULL значениями из левой таблицы
        if (!matched) {
            Row null_row = create_null_row(schema1);
            joined_rows.push_back({ null_row, row2 });
        }
    }

    std::cout << "[PERFORM RIGHT JOIN] Result: " << joined_rows.size() << " rows" << std::endl;
    return joined_rows;
}

void SQLAdapter::execute_join(const SQLCommand& cmd) {
    std::cout << "[EXEC JOIN] Starting " << cmd.join_type << " JOIN operation" << std::endl;

    auto table1 = db.get_table(cmd.table_name);
    auto table2 = db.get_table(cmd.join_table);

    if (!table1 || !table2) {
        std::cout << "Error: One or both tables not found" << std::endl;
        if (!table1) std::cout << "Table not found: " << cmd.table_name << std::endl;
        if (!table2) std::cout << "Table not found: " << cmd.join_table << std::endl;
        return;
    }

    // Извлекаем имена столбцов для JOIN
    std::string join_col1 = extract_column_name(cmd.join_on_left);
    std::string join_col2 = extract_column_name(cmd.join_on_right);

    std::cout << "[EXEC JOIN] Using columns for join: '" << join_col1 << "' and '" << join_col2 << "'" << std::endl;

    // Проверяем, что столбцы существуют
    const Schema& schema1 = table1->get_schema();
    const Schema& schema2 = table2->get_schema();

    const Column* col1 = schema1.get_column(join_col1);
    const Column* col2 = schema2.get_column(join_col2);

    if (!col1 || !col2) {
        std::cout << "Error: JOIN columns not found in tables" << std::endl;
        if (!col1) std::cout << "Column '" << join_col1 << "' not found in table '" << cmd.table_name << "'" << std::endl;
        if (!col2) std::cout << "Column '" << join_col2 << "' not found in table '" << cmd.join_table << "'" << std::endl;
        return;
    }

    std::vector<std::pair<Row, Row>> joined_rows;

    // Выполняем JOIN в зависимости от типа
    if (cmd.join_type == "INNER") {
        joined_rows = perform_inner_join(cmd, table1, table2);
    }
    else if (cmd.join_type == "LEFT") {
        joined_rows = perform_left_join(cmd, table1, table2);
    }
    else if (cmd.join_type == "RIGHT") {
        joined_rows = perform_right_join(cmd, table1, table2);
    }
    else {
        std::cout << "Unsupported JOIN type: " << cmd.join_type << std::endl;
        return;
    }

    // Применяем WHERE условия если есть
    if (!cmd.where_conditions.empty()) {
        std::cout << "[EXEC JOIN] Applying WHERE condition: "
            << cmd.where_conditions[0].first << " "
            << cmd.where_operator << " "
            << cmd.where_conditions[0].second << std::endl;

        std::vector<std::pair<Row, Row>> filtered_rows;

        std::string where_column = extract_column_name(cmd.where_conditions[0].first);
        std::string where_value = cmd.where_conditions[0].second;
        std::string where_op = cmd.where_operator;

        // Определяем, к какой таблице относится WHERE условие
        bool is_table1_column = schema1.get_column(where_column) != nullptr;
        bool is_table2_column = schema2.get_column(where_column) != nullptr;

        if (!is_table1_column && !is_table2_column) {
            // Если столбец с квалификатором (table.column)
            size_t dot_pos = cmd.where_conditions[0].first.find('.');
            if (dot_pos != std::string::npos) {
                std::string table_name = cmd.where_conditions[0].first.substr(0, dot_pos);
                where_column = cmd.where_conditions[0].first.substr(dot_pos + 1);

                is_table1_column = (table_name == cmd.table_name);
                is_table2_column = (table_name == cmd.join_table);
            }
        }

        for (const auto& pair : joined_rows) {
            bool passes_filter = false;
            const Row& row_to_check = is_table1_column ? pair.first : pair.second;
            const Schema& row_schema = is_table1_column ? schema1 : schema2;

            const Column* where_col = row_schema.get_column(where_column);
            if (!where_col) {
                // Столбец не найден
                continue;
            }

            try {
                if (where_op == "=") {
                    switch (where_col->type) {
                    case DataType::INTEGER: {
                        int actual = row_to_check.get_int(where_column);
                        int expected = std::stoi(where_value);
                        passes_filter = (actual == expected);
                        break;
                    }
                    case DataType::VARCHAR: {
                        std::string actual = row_to_check.get_string(where_column);
                        passes_filter = (actual == where_value);
                        break;
                    }
                    case DataType::BOOLEAN: {
                        bool actual = row_to_check.get_bool(where_column);
                        bool expected = (where_value == "true" || where_value == "1");
                        passes_filter = (actual == expected);
                        break;
                    }
                    default:
                        passes_filter = true;
                    }
                }
                else if (where_op == ">") {
                    int actual = row_to_check.get_int(where_column);
                    int expected = std::stoi(where_value);
                    passes_filter = (actual > expected);
                }
                else if (where_op == "<") {
                    int actual = row_to_check.get_int(where_column);
                    int expected = std::stoi(where_value);
                    passes_filter = (actual < expected);
                }
                else if (where_op == "!=") {
                    std::string actual = row_to_check.get_string(where_column);
                    passes_filter = (actual != where_value);
                }
            }
            catch (...) {
                // Если не удалось применить фильтр
                passes_filter = false;
            }

            if (passes_filter) {
                filtered_rows.push_back(pair);
            }
        }

        joined_rows = filtered_rows;
        std::cout << "[EXEC JOIN] After WHERE filtering: " << joined_rows.size() << " rows" << std::endl;
    }

    // Отображаем результаты
    display_join_results(joined_rows, schema1, schema2, cmd);
}

void SQLAdapter::display_join_results(
    const std::vector<std::pair<Row, Row>>& joined_rows,
    const Schema& schema1,
    const Schema& schema2,
    const SQLCommand& cmd) {

    std::cout << "\n═══════════════════════════════════════════════════════════" << std::endl;
    std::cout << "JOIN Results (" << cmd.join_type << " JOIN)" << std::endl;
    std::cout << "Table 1: " << cmd.table_name << std::endl;
    std::cout << "Table 2: " << cmd.join_table << std::endl;
    std::cout << "Total rows: " << joined_rows.size() << std::endl;
    std::cout << "═══════════════════════════════════════════════════════════\n" << std::endl;

    if (joined_rows.empty()) {
        std::cout << "No matching rows found." << std::endl;
        return;
    }

    // Определяем, какие столбцы показывать
    std::vector<std::string> columns_to_display;

    if (cmd.select_columns.empty() ||
        (cmd.select_columns.size() == 1 && cmd.select_columns[0] == "*")) {
        // Показываем все столбцы из обеих таблиц
        for (const auto& col : schema1) {
            columns_to_display.push_back(cmd.table_name + "." + col.name);
        }
        for (const auto& col : schema2) {
            columns_to_display.push_back(cmd.join_table + "." + col.name);
        }
    }
    else {
        // Показываем только указанные столбцы
        columns_to_display = cmd.select_columns;
    }

    // Заголовок таблицы
    std::cout << std::setw(5) << std::left << "#";
    for (const auto& col : columns_to_display) {
        std::cout << std::setw(20) << std::left << col << " | ";
    }
    std::cout << "\n" << std::string(columns_to_display.size() * 25, '-') << "\n";

    // Данные (ограничиваем вывод 20 строками для читаемости)
    size_t max_rows_to_display = std::min(joined_rows.size(), (size_t)20);
    for (size_t i = 0; i < max_rows_to_display; i++) {
        const auto& [row1, row2] = joined_rows[i];

        std::cout << std::setw(5) << std::left << (i + 1);

        for (const auto& col_display : columns_to_display) {
            // Определяем, из какой таблицы этот столбец
            std::string table_name, column_name;
            size_t dot_pos = col_display.find('.');

            if (dot_pos != std::string::npos) {
                table_name = col_display.substr(0, dot_pos);
                column_name = col_display.substr(dot_pos + 1);
            }
            else {
                column_name = col_display;
                // Пробуем найти столбец в обеих таблицах
                if (schema1.get_column(column_name)) {
                    table_name = cmd.table_name;
                }
                else if (schema2.get_column(column_name)) {
                    table_name = cmd.join_table;
                }
            }

            try {
                if (table_name == cmd.table_name) {
                    const Column* col = schema1.get_column(column_name);
                    if (col) {
                        switch (col->type) {
                        case DataType::INTEGER:
                            std::cout << std::setw(20) << std::left << row1.get_int(column_name) << " | ";
                            break;
                        case DataType::DOUBLE:
                            std::cout << std::setw(20) << std::left << std::fixed << std::setprecision(2)
                                << row1.get_double(column_name) << " | ";
                            break;
                        case DataType::VARCHAR:
                            std::cout << std::setw(20) << std::left << row1.get_string(column_name) << " | ";
                            break;
                        case DataType::BOOLEAN:
                            std::cout << std::setw(20) << std::left << (row1.get_bool(column_name) ? "true" : "false") << " | ";
                            break;
                        }
                    }
                    else {
                        std::cout << std::setw(20) << std::left << "N/A" << " | ";
                    }
                }
                else if (table_name == cmd.join_table) {
                    const Column* col = schema2.get_column(column_name);
                    if (col) {
                        switch (col->type) {
                        case DataType::INTEGER:
                            std::cout << std::setw(20) << std::left << row2.get_int(column_name) << " | ";
                            break;
                        case DataType::DOUBLE:
                            std::cout << std::setw(20) << std::left << std::fixed << std::setprecision(2)
                                << row2.get_double(column_name) << " | ";
                            break;
                        case DataType::VARCHAR:
                            std::cout << std::setw(20) << std::left << row2.get_string(column_name) << " | ";
                            break;
                        case DataType::BOOLEAN:
                            std::cout << std::setw(20) << std::left << (row2.get_bool(column_name) ? "true" : "false") << " | ";
                            break;
                        }
                    }
                    else {
                        std::cout << std::setw(20) << std::left << "N/A" << " | ";
                    }
                }
                else {
                    std::cout << std::setw(20) << std::left << "?" << " | ";
                }
            }
            catch (...) {
                std::cout << std::setw(20) << std::left << "NULL" << " | ";
            }
        }
        std::cout << "\n";
    }

    if (joined_rows.size() > max_rows_to_display) {
        std::cout << "... (" << (joined_rows.size() - max_rows_to_display) << " more rows)\n";
    }

    std::cout << "\n═══════════════════════════════════════════════════════════" << std::endl;
    std::cout << "Total: " << joined_rows.size() << " rows returned" << std::endl;
}

std::string SQLAdapter::to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string SQLAdapter::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";

    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> SQLAdapter::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;

    while (std::getline(ss, token, delimiter)) {
        token = trim(token);
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }

    return tokens;
}

bool SQLAdapter::contains(const std::string& str, const std::string& substr) {
    return str.find(substr) != std::string::npos;
}

void SQLAdapter::print_command(const SQLCommand& cmd) const {
    std::cout << "\n=== SQL COMMAND DEBUG INFO ===\n";
    std::cout << "Type: ";

    switch (cmd.type) {
    case SQLCommand::CREATE_TABLE: std::cout << "CREATE_TABLE"; break;
    case SQLCommand::DROP_TABLE: std::cout << "DROP_TABLE"; break;
    case SQLCommand::INSERT: std::cout << "INSERT"; break;
    case SQLCommand::SELECT: std::cout << "SELECT"; break;
    case SQLCommand::UPDATE: std::cout << "UPDATE"; break;
    case SQLCommand::DELETE: std::cout << "DELETE"; break;
    case SQLCommand::CREATE_INDEX: std::cout << "CREATE_INDEX"; break;
    case SQLCommand::DROP_INDEX: std::cout << "DROP_INDEX"; break;
    case SQLCommand::SHOW_TABLES: std::cout << "SHOW_TABLES"; break;
    case SQLCommand::DESCRIBE_TABLE: std::cout << "DESCRIBE_TABLE"; break;
    case SQLCommand::JOIN: std::cout << "JOIN"; break;
    case SQLCommand::UNKNOWN: std::cout << "UNKNOWN"; break;
    }

    std::cout << "\nTable name: '" << cmd.table_name << "'\n";

    if (!cmd.columns.empty()) {
        std::cout << "Columns (" << cmd.columns.size() << "):\n";
        for (const auto& col : cmd.columns) {
            std::cout << "  " << col.first << " -> " << col.second << "\n";
        }
    }

    if (!cmd.values.empty()) {
        std::cout << "Values (" << cmd.values.size() << "):\n";
        for (const auto& val : cmd.values) {
            std::cout << "  " << val.first << " = " << val.second << "\n";
        }
    }

    if (!cmd.select_columns.empty()) {
        std::cout << "Select columns (" << cmd.select_columns.size() << "):\n";
        for (const auto& col : cmd.select_columns) {
            std::cout << "  " << col << "\n";
        }
    }

    if (!cmd.set_clauses.empty()) {
        std::cout << "SET clauses (" << cmd.set_clauses.size() << "):\n";
        for (const auto& clause : cmd.set_clauses) {
            std::cout << "  " << clause.first << " = " << clause.second << "\n";
        }
    }

    if (!cmd.where_conditions.empty()) {
        std::cout << "WHERE conditions (" << cmd.where_conditions.size() << "):\n";
        for (const auto& cond : cmd.where_conditions) {
            std::cout << "  " << cond.first << " " << cmd.where_operator
                << " " << cond.second << "\n";
        }
    }

    if (!cmd.index_column.empty()) {
        std::cout << "Index column: '" << cmd.index_column << "'\n";
    }

    if (cmd.type == SQLCommand::JOIN) {
        std::cout << "Join type: " << cmd.join_type << "\n";
        std::cout << "Join table: " << cmd.join_table << "\n";
        std::cout << "Join ON: " << cmd.join_on_left << " = " << cmd.join_on_right << "\n";
        if (!cmd.extra_where_conditions.empty()) {
            std::cout << "Additional WHERE conditions:\n";
            for (const auto& cond : cmd.extra_where_conditions) {
                std::cout << "  " << cond << "\n";
            }
        }
    }

    std::cout << "==============================\n\n";
}