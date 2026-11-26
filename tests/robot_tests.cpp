#include "r2d2/robot.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) { ++failures; std::cerr << "FALHA: " << message << '\n'; }
}
std::string solution(const bd1::RobotWorld& world) {
    auto heading = world.heading();
    std::ostringstream commands;
    auto face = [&](bd1::Heading target) {
        while (heading != target) {
            commands << "turn_right()\n";
            heading = static_cast<bd1::Heading>((static_cast<int>(heading)+1)%4);
        }
    };
    const int rows = world.goal().row - world.origin().row;
    const int columns = world.goal().column - world.origin().column;
    if (rows) { face(rows > 0 ? bd1::Heading::South : bd1::Heading::North); commands << "move(" << std::abs(rows) << ")\n"; }
    if (columns) { face(columns > 0 ? bd1::Heading::East : bd1::Heading::West); commands << "move(" << std::abs(columns) << ")\n"; }
    return commands.str();
}
void test_scenarios() {
    for (const int dimension : {3, 9, 30}) {
        for (std::uint32_t seed=0; seed<100; ++seed) {
            const bd1::RobotWorld world(seed, dimension, dimension);
            const int limit = std::min((3*dimension+9)/10, dimension/2);
            check(world.origin().row <= limit && world.origin().column <= limit,
                  "regiao inicial acompanha dimensoes configuraveis");
            check(world.goal().row <= dimension && world.goal().column <= dimension &&
                  world.minimum_distance()*10 >= world.maximum_distance()*6,
                  "destino respeita faixa na grade configuravel");
        }
    }
    bool rejected = false;
    try { bd1::RobotWorld invalid(42, 1, 30); } catch (const std::invalid_argument&) { rejected = true; }
    check(rejected, "dimensoes fora da faixa rejeitadas");
    for (std::uint32_t seed=0; seed<1000; ++seed) {
        const bd1::RobotWorld w(seed), same(seed);
        check(w.origin().row >= 1 && w.origin().row <= 3 &&
              w.origin().column >= 1 && w.origin().column <= 3, "origem na regiao inicial");
        check(w.goal().row >= 1 && w.goal().row <= 10 &&
              w.goal().column >= 1 && w.goal().column <= 10, "destino dentro da grade");
        check(w.minimum_distance()*10 >= w.maximum_distance()*6 &&
              w.minimum_distance() <= w.maximum_distance(), "distancia entre 60 e 100 por cento");
        check(w.origin() == same.origin() && w.goal() == same.goal(), "semente reproduz cenario");
        check(w.distance() == 0 && w.position() == w.origin() && !w.at_goal(), "estado inicial");
    }
}
void test_movement() {
    bd1::RobotWorld w(42);
    const auto origin = w.position();
    w.turn_left();
    check(w.heading() == bd1::Heading::East, "esquerda partindo de sul aponta leste");
    check(bd1::execute_robot_command(w, "orientation()").message == "Leste >",
          "orientacao pode ser consultada pelo console");
    w.turn_right();
    check(w.heading() == bd1::Heading::South && w.position() == origin && w.distance() == 0,
          "giro altera somente orientacao");
    for (int i=0; i<4; ++i) w.turn_right();
    check(w.heading() == bd1::Heading::South, "quatro giros fecham volta");
    std::string message;
    check(!w.move(-1, message) && !w.move(std::numeric_limits<std::int64_t>::max(), message), "distancias invalidas rejeitadas");
    check(w.position() == origin && w.distance() == 0, "comando rejeitado preserva estado");
    check(w.move(0, message) && w.distance() == 0, "zero nao desloca");
    check(w.move(1, message) && w.position().row == origin.row+1 && w.distance() == 1, "movimento sul e contador");
    w.turn_right();
    check(w.move(w.position().column-1, message), "chega a borda oeste");
    check(!w.front_clear(), "sensor detecta borda");
    const auto border = w.position();
    check(!w.move(1, message) && w.position() == border, "nao atravessa borda");
}
void test_sessions() {
    for (const std::uint32_t seed : {0u, 1u, 42u, 123u, 4294967295u}) {
        bd1::RobotWorld w(seed);
        std::istringstream input("move(true)\nmove(-1)\nmove(999999999999999999999999999)\nmove(1); move(1)\nint x = 1;\nfront_clear()\nat_goal()\n" + solution(w));
        std::ostringstream output;
        check(bd1::run_robot_terminal(input, output, seed) == 0, "sessao manual chega ao destino");
        const auto text = output.str();
        check(text.find("MISSAO CONCLUIDA") != std::string::npos, "mensagem de sucesso");
        check(text.find("Distancia total: " + std::to_string(w.minimum_distance())) != std::string::npos,
              "trajeto executado tem distancia correta apos entradas invalidas");
        check(text.find("R robo | X destino | A origem") != std::string::npos, "mapa e legenda");
    }
    for (const auto command : {"sair\n", "stop ( );\n", ""}) {
        std::istringstream input(command);
        std::ostringstream output;
        check(bd1::run_robot_terminal(input, output, 42) == 2, "cancelamento e EOF nao concluem missao");
    }
}
}
int main() {
    test_scenarios(); test_movement(); test_sessions();
    if (failures) return 1;
    std::cout << "todos os testes do robo passaram\n";
}
