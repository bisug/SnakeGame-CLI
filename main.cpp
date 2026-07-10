#include "game.h"
#include "terminal.h"

#include <iostream>

int main() {
    try {
        snake::Terminal term;   // raw terminal mode for the program lifetime
        snake::Game game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
