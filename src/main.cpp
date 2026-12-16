/**
 * Entry point: creates and runs the Application.
 * Setup errors are thrown as exceptions; they are printed here and the app exits with failure.
 */

#include "Application.h"

#include <cstdlib>
#include <exception>
#include <iostream>

int main() {
    try {
        Application app;
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
