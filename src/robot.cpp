#include "r2d2/robot.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>
#include "r2d2/lexer.hpp"
#include "r2d2/parser.hpp"

namespace bd1 {
namespace {
constexpr std::array<GridPosition, 4> directions{{{-1,0}, {0,1}, {1,0}, {0,-1}}};
constexpr std::array<const char*, 4> headings{{"Norte ^", "Leste >", "Sul v", "Oeste <"}};
int manhattan(GridPosition a, GridPosition b) {
    return std::abs(a.row-b.row) + std::abs(a.column-b.column);
}
std::string trim(std::string text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}
void help(std::ostream& out) {
    out << "Comandos (um por linha):\n"
        << "  move(3)         Avanca ate 3 celulas na orientacao atual\n"
        << "  turn_left()     Gira 90 graus a esquerda, sem deslocamento\n"
        << "  turn_right()    Gira 90 graus a direita, sem deslocamento\n"
        << "  front_clear()   Consulta se a proxima celula esta livre\n"
        << "  at_goal()       Consulta se chegou ao destino\n"
        << "  mapa            Redesenha o mapa\n"
        << "  ajuda           Mostra os comandos\n"
        << "  sair / stop()   Encerra a tentativa\n"
        << "Ponto e virgula e opcional. Nao ha obstaculos neste cenario.\n";
}
}
RobotWorld::RobotWorld(std::uint32_t seed, int rows, int columns)
    : seed_(seed), rows_(rows), columns_(columns) {
    if (rows < 3 || rows > 30 || columns < 3 || columns > 30)
        throw std::invalid_argument("Dimensoes devem estar entre 3 e 30.");
    std::mt19937 random(seed);
    std::uniform_int_distribution<int> start_row(1, std::min((3*rows+9)/10, rows/2));
    std::uniform_int_distribution<int> start_column(1, std::min((3*columns+9)/10, columns/2));
    origin_ = {start_row(random), start_column(random)};
    position_ = origin_;
    std::vector<GridPosition> eligible;
    const int lower = (6 * maximum_distance() + 9) / 10;
    for (int row=1; row<=rows_; ++row) {
        for (int column=1; column<=columns_; ++column) {
            if (manhattan(origin_, {row,column}) >= lower) eligible.push_back({row,column});
        }
    }
    std::uniform_int_distribution<std::size_t> destination(0, eligible.size()-1);
    goal_ = eligible[destination(random)];
}
int RobotWorld::minimum_distance() const { return manhattan(origin_, goal_); }
int RobotWorld::maximum_distance() const {
    return std::max(origin_.row-1, rows_-origin_.row) +
           std::max(origin_.column-1, columns_-origin_.column);
}
bool RobotWorld::front_clear() const {
    const auto delta = directions[static_cast<int>(heading_)];
    const GridPosition next{position_.row + delta.row, position_.column + delta.column};
    return next.row >= 1 && next.row <= rows_ && next.column >= 1 && next.column <= columns_;
}
void RobotWorld::turn_left() {
    heading_ = static_cast<Heading>((static_cast<int>(heading_) + 3) % 4);
}
void RobotWorld::turn_right() {
    heading_ = static_cast<Heading>((static_cast<int>(heading_) + 1) % 4);
}
bool RobotWorld::move(std::int64_t steps, std::string& message) {
    if (steps < 0) { message = "A distancia deve ser um inteiro nao negativo."; return false; }
    const auto delta = directions[static_cast<int>(heading_)];
    const int available = delta.row < 0 ? position_.row-1 : delta.row > 0 ? rows_-position_.row :
                          delta.column < 0 ? position_.column-1 : columns_-position_.column;
    if (steps > available) {
        message = "Movimento rejeitado: limite do mapa. Disponivel nessa direcao: " + std::to_string(available) + ".";
        return false;
    }
    std::int64_t moved = 0;
    for (; moved < steps && !at_goal(); ++moved) {
        position_.row += delta.row;
        position_.column += delta.column;
        ++distance_;
    }
    message = "Avancou " + std::to_string(moved) + " celula(s).";
    return true;
}
void RobotWorld::render(std::ostream& out) const {
    out << "R2-D2 | MISSAO MANUAL | MAPA " << rows_ << " x " << columns_ << " | semente " << seed_ << '\n'
        << "Origem A=(" << origin_.row << ',' << origin_.column << ")  Destino X=("
        << goal_.row << ',' << goal_.column << ")\n"
        << "R=(" << position_.row << ',' << position_.column << ")  Orientacao: "
        << headings[static_cast<int>(heading_)] << "  Distancia percorrida: " << distance_ << '\n'
        << "Menor distancia A-X: " << minimum_distance() << "  Alcance maximo de A: " << maximum_distance() << "\n\n    ";
    for (int column=1; column<=columns_; ++column) out << std::setw(3) << column;
    out << "\n    +" << std::string(3 * columns_, '-') << "+\n";
    for (int row=1; row<=rows_; ++row) {
        out << std::setw(3) << row << " |";
        for (int column=1; column<=columns_; ++column) {
            const GridPosition p{row,column};
            const char tile = p == position_ ? 'R' : p == goal_ ? 'X' : p == origin_ ? 'A' : '.';
            out << ' ' << tile << ' ';
        }
        out << "|\n";
    }
    out << "    +" << std::string(3 * columns_, '-') << "+\n"
        << "R robo | X destino | A origem | . livre\n"
        << "Giros nao deslocam. move(n) avanca na orientacao indicada.\n";
}
RobotCommandResult execute_robot_command(RobotWorld& world, std::string line) {
    line = trim(line);
    if (!line.empty() && line.back() == ';') line = trim(line.substr(0, line.size()-1));
    if (line == "mapa") return {true, false, "Mapa atualizado."};
    if (line == "ajuda" || line == "help") return {true, false, "move(3) | turn_left() | turn_right() | front_clear() | at_goal() | stop()"};
    if (line == "front_clear()") return {true, false, world.front_clear() ? "true" : "false"};
    if (line == "at_goal()") return {true, false, world.at_goal() ? "true" : "false"};
    if (line == "orientation()") return {true, false, headings[static_cast<int>(world.heading())]};
    if (line == "sair" || line == "stop()") return {true, true, "Tentativa encerrada; missao incompleta."};
    if (world.at_goal()) return {false, false, "Missao concluida. Gere um novo cenario."};
    // Reuse the BD-1 front-end; permit exactly one robot action with a literal distance.
    std::istringstream source("mission main() { " + line + "; }");
    const auto lexical = Lexer{}.scan(source);
    if (!lexical.success()) { return {false, false, "Comando invalido: erro lexico. Digite ajuda."}; }
    const auto parsed = Parser{}.parse(lexical.tokens);
    if (!parsed.success() || parsed.ast->children.at(0)->children.size() != 1) {
        return {false, false, "Digite um comando por vez, como move(3) ou turn_left()."};
    }
    const auto& action = *parsed.ast->children.at(0)->children.at(0);
    std::string message;
    if (action.kind == AstKind::Stop) { return {true, true, "Tentativa encerrada; missao incompleta."}; }
    if (action.kind == AstKind::TurnLeft) { world.turn_left(); message = "Girou 90 graus a esquerda."; }
    else if (action.kind == AstKind::TurnRight) { world.turn_right(); message = "Girou 90 graus a direita."; }
    else if (action.kind == AstKind::Move && action.children.at(0)->kind == AstKind::IntegerLiteral) {
        std::int64_t steps = 0;
        const auto& value = action.children.at(0)->value;
        const auto converted = std::from_chars(value.data(), value.data()+value.size(), steps);
        if (converted.ec != std::errc{}) { return {false, false, "Distancia invalida."}; }
        if (!world.move(steps, message)) { return {false, false, message}; }
    } else { return {false, false, "Use move(inteiro nao negativo), turn_left() ou turn_right(). Digite ajuda."}; }
    if (world.at_goal()) message += " MISSAO CONCLUIDA: R chegou a X!";
    return {true, false, message};
}
int run_robot_terminal(std::istream& input, std::ostream& output, std::uint32_t seed, bool clear_screen) {
    RobotWorld world(seed);
    auto redraw = [&] {
        if (clear_screen) output << "\x1b[2J\x1b[H";
        world.render(output);
    };
    redraw();
    output << "Objetivo: conduza R ate X. Digite ajuda para ver os comandos.\n";
    std::string line;
    while (true) {
        output << "\ncomando> " << std::flush;
        if (!std::getline(input, line)) { output << "\nEntrada encerrada; missao incompleta.\n"; return 2; }
        line = trim(line);
        if (!line.empty() && line.back() == ';') line = trim(line.substr(0, line.size()-1));
        if (line.empty()) continue;
        if (line == "ajuda" || line == "help") { help(output); continue; }
        if (line == "mapa") { redraw(); continue; }
        if (line == "sair" || line == "stop()") { output << "Tentativa encerrada; missao incompleta.\n"; return 2; }
        if (line == "front_clear()") { output << (world.front_clear() ? "true" : "false") << '\n'; continue; }
        if (line == "at_goal()") { output << (world.at_goal() ? "true" : "false") << '\n'; continue; }

        const auto result = execute_robot_command(world, line);
        if (!result.ok) { output << result.message << '\n'; continue; }
        if (result.stopped) { output << result.message << '\n'; return 2; }
        redraw();
        output << result.message << '\n';
        if (world.at_goal()) {
            output << "MISSAO CONCLUIDA: R chegou a X!\nDistancia total: " << world.distance() << " celula(s).\n";
            return 0;
        }
    }
}
} // namespace bd1
