#include "console_ui.h"
#include <iostream>
#include <exception>
#include <windows.h>

int main() {
    // Устанавливаем кодировку UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // Устанавливаем русскую локаль
    setlocale(LC_ALL, "Russian");

    std::cout << "========================================" << std::endl;
    std::cout << "      LLP Database System v2.0" << std::endl;
    std::cout << "========================================" << std::endl;

    try {
        ConsoleUI ui;
        ui.run();
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "\nERROR: " << e.what() << std::endl;
        std::cerr << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }
}