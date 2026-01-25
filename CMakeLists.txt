cmake_minimum_required(VERSION 3.8)

project(LLP_Database)

set(CMAKE_CXX_STANDARD 17)

# Настройка директорий
include_directories(${CMAKE_SOURCE_DIR}/include)

# Список исходных файлов
set(SOURCE_FILES
    src/database.cpp
    src/file_manager.cpp
    src/query.cpp
    src/row.cpp
    src/schema.cpp
    src/table.cpp
    src/index.cpp
    src/sql_adapter.cpp
    src/console_ui.cpp
    src/complete_tests.cpp
    src/llama_integration.cpp
    main.cpp
)

# Создание исполняемого файла
add_executable(llp_db ${SOURCE_FILES})

# Настройки компилятора
if(MSVC)
    target_compile_options(llp_db PRIVATE /W4 /EHsc)
else()
    target_compile_options(llp_db PRIVATE -Wall -Wextra -Werror -std=c++17)
endif()

# Создаем папку для выходных файлов
set_target_properties(llp_db PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Копируем демо-скрипт
#configure_file(demo.sql ${CMAKE_BINARY_DIR}/demo.sql COPYONLY)