#include "r2d2/robot.hpp"
#include <charconv>
#include <iostream>
#include <random>
#include <string_view>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

int main(int argc, char* argv[]) {
    std::uint32_t seed = 0;
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << "Uso: r2d2-robot [--seed inteiro]\nMapa 10x10; origem na regiao 3x3 inicial; destino entre 60% e 100% do alcance.\n";
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--seed") {
        const std::string_view value(argv[2]);
        const auto result = std::from_chars(value.data(), value.data()+value.size(), seed);
        if (result.ec != std::errc{} || result.ptr != value.data()+value.size()) {
            std::cerr << "Semente invalida: informe inteiro de 0 a 4294967295.\n"; return 64;
        }
    } else if (argc != 1) { std::cerr << "Uso: r2d2-robot [--seed inteiro]\n"; return 64; }
    else { seed = std::random_device{}(); }
    bool clear_screen = false;
#ifdef _WIN32
    const auto console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(console, &mode))
        clear_screen = SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    clear_screen = isatty(STDOUT_FILENO) != 0;
#endif
    return bd1::run_robot_terminal(std::cin, std::cout, seed, clear_screen);
}
