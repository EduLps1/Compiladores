#include "r2d2/robot.hpp"
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc != 4) return 64;
    std::uint32_t seed = 0;
    int rows = 0, columns = 0;
    auto parse = [](const char* text, auto& value) {
        const std::string_view input(text);
        const auto result = std::from_chars(input.data(), input.data()+input.size(), value);
        return result.ec == std::errc{} && result.ptr == input.data()+input.size();
    };
    if (!parse(argv[1], rows) || !parse(argv[2], columns) || !parse(argv[3], seed)) return 64;
    try {
        bd1::RobotWorld world(seed, rows, columns);
        bool stopped = false;
        auto snapshot = [&](const bd1::RobotCommandResult& result) {
            auto position = [&](bd1::GridPosition p) { std::cout << '[' << p.row << ',' << p.column << ']'; };
            std::cout << "{\"rows\":" << rows << ",\"columns\":" << columns << ",\"seed\":" << seed << ",\"origin\":";
            position(world.origin()); std::cout << ",\"goal\":"; position(world.goal());
            std::cout << ",\"position\":"; position(world.position());
            std::cout << ",\"heading\":" << static_cast<int>(world.heading())
                << ",\"distance\":" << world.distance() << ",\"minimum\":" << world.minimum_distance()
                << ",\"maximum\":" << world.maximum_distance() << ",\"complete\":" << (world.at_goal() ? "true" : "false")
                << ",\"stopped\":" << (stopped ? "true" : "false") << ",\"ok\":" << (result.ok ? "true" : "false")
                << ",\"message\":" << std::quoted(result.message) << "}\n" << std::flush;
        };
        snapshot({true, false, "Cenario pronto. Conduza R ate X."});
        std::string command;
        while (std::getline(std::cin, command)) {
            const auto result = stopped ? bd1::RobotCommandResult{false, true, "Tentativa encerrada. Gere um novo cenario."}
                                        : bd1::execute_robot_command(world, command);
            stopped = stopped || result.stopped;
            snapshot(result);
        }
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 64; }
}
