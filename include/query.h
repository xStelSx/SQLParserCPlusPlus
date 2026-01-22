#ifndef QUERY_H
#define QUERY_H

#include <string>
#include <chrono>
#include <random>
#include <functional>

// Вспомогательные функции для тестирования
std::string random_string(size_t length);

// Тестовые функции
void test_O1_insertion();
void test_On_selection();
void test_Onm_update();
void test_O1_memory();
void test_file_size_growth();

#endif // QUERY_H