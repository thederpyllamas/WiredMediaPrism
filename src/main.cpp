#include "app/Application.hpp"

#include <iostream>

int main(int, char**) {
    wmp::Application application;
    if (!application.initialize()) {
        application.shutdown();
        return 1;
    }
    const int result = application.run();
    application.shutdown();
    std::cout << "WiredMediaPrism exited cleanly\n";
    return result;
}
