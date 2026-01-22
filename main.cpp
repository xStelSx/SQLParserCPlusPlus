#include "console_ui.h"
#include <iostream>
#include <exception>

int main() {
    setlocale(LC_ALL, "rus");
    try {
        ConsoleUI ui;
        ui.run();
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "\nFATAL ERROR: " << e.what() << std::endl;
        return 1;
    }
}