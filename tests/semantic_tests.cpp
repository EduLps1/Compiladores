#include <iostream>
#include <sstream>
#include <string_view>
#include "r2d2/lexer.hpp"
#include "r2d2/parser.hpp"
#include "r2d2/semantic.hpp"

namespace {
int failures = 0;
void check(bool ok, std::string_view message) {
    if (!ok) { ++failures; std::cerr << "FALHA: " << message << '\n'; }
}
struct Fixture {
    bd1::ParseResult parsed;
    bd1::SemanticResult semantic;
    explicit Fixture(std::string_view body) {
        std::istringstream input("mission main() { " + std::string(body) + " }");
        const auto lexical = bd1::Lexer{}.scan(input);
        parsed = bd1::Parser{}.parse(lexical.tokens);
        check(lexical.success() && parsed.success(), "fixture valida");
        if (parsed.success()) semantic = bd1::SemanticAnalyzer{}.analyze(*parsed.ast);
    }
    bool has(std::string_view code) const {
        for (const auto& d : semantic.diagnostics) if (d.code == code) return true;
        return false;
    }
};
void test_types() {
    Fixture valid("int x = 1 + 2 * 3; bool b = x >= 2 && !false; x += 1; x++; b = front_clear() || at_goal(); if (b) { move(x); }");
    check(valid.semantic.success(), "tipos e operadores validos");
    bool has_bool = false;
    for (const auto& [node, type] : valid.semantic.types)
        if (node->kind == bd1::AstKind::BinaryExpression && node->value == ">=")
            has_bool = type == bd1::ValueType::Boolean;
    check(has_bool, "comparacao anotada bool");
    for (const auto source : {"int x = true;", "bool b = 1;", "bool b = true; b++;",
                              "move(false);", "if (1) {}", "repeat true {}",
                              "bool b = true; b += false;", "bool b = 1 == true;",
                              "int x = !1;", "bool b = true < false;"}) {
        Fixture invalid(source);
        check(invalid.has("E003"), source);
    }
}
void test_scopes() {
    Fixture f("int x = 1; { bool x = true; if(x) {} } move(x); for(int i=0; i<2; i++) { move(i); } move(i);");
    check(f.has("E001"), "i nao vaza do for");
    check(f.semantic.symbols.size() == 3, "sombreamento mantem simbolos distintos");
    bool outer_use = false, inner_use = false;
    for (const auto& [node, id] : f.semantic.bindings) {
        if (node->kind == bd1::AstKind::Identifier && node->value == "x") {
            outer_use = outer_use || id == 0;
            inner_use = inner_use || id == 1;
        }
    }
    check(outer_use && inner_use, "referencias vinculadas ao escopo correto");
    Fixture duplicate("int x = 1; bool x = false;");
    check(duplicate.has("E002"), "duplicacao no escopo rejeitada");
    Fixture forward("move(x); int x = 1;");
    check(forward.has("E001"), "uso antes da declaracao rejeitado");
    Fixture undeclared("x = 1;");
    check(undeclared.semantic.diagnostics.size() == 1 && undeclared.has("E001"), "erro de nome sem cascata");
}
void test_control() {
    Fixture invalid("break; continue; switch(1) {case 1: break; case 1: continue; default: break; default: break;}");
    check(invalid.has("E004") && invalid.has("E005"), "contexto break/continue");
    check(invalid.has("E006") && invalid.has("E007"), "rotulos duplicados");
    Fixture valid("for (;;) { switch(1) { case 1: continue; default: break; } break; } do {} while(false); while(true) { break; } repeat 2 { continue; }");
    check(valid.semantic.success(), "controle aninhado valido");
    Fixture mismatch("switch(true) { case 1: break; }");
    check(mismatch.has("E003"), "tipo do case deve corresponder ao seletor");
}
void test_robot_commands() {
    Fixture f("int passos = 0; move(2); passos += 2; turn_left(); move(2); passos += 2; turn_right(); stop();");
    check(f.semantic.success(), "movimentos e giros aceitos pela semantica");
    if (!f.parsed.ast) return;
    const auto& nodes = f.parsed.ast->children.at(0)->children;
    check(nodes.size() == 8, "ordem de comandos preservada");
    if (nodes.size() != 8) return;
    check(nodes[1]->kind == bd1::AstKind::Move && nodes[1]->children.size() == 1,
          "move possui argumento de distancia");
    check(nodes[3]->kind == bd1::AstKind::TurnLeft && nodes[3]->children.empty(),
          "giro esquerdo e comando independente sem distancia");
    check(nodes[6]->kind == bd1::AstKind::TurnRight && nodes[6]->children.empty(),
          "giro direito e comando independente sem distancia");
    check(f.semantic.types.at(nodes[1]->children[0].get()) == bd1::ValueType::Integer,
          "distancia anotada como inteiro");
}
void test_pending_and_output() {
    Fixture f("int x; return 1;");
    check(f.semantic.success() && !f.semantic.complete() && f.semantic.pending.size() == 2,
          "politicas pendentes nao aprovam programa completo");
    check(!f.semantic.symbols.front().explicit_initializer, "registro do inicializador explicito");
    const auto before = bd1::ast_to_string(*f.parsed.ast);
    std::ostringstream table, tree;
    bd1::print_symbol_table(f.semantic, table);
    bd1::print_typed_ast(*f.parsed.ast, f.semantic, tree);
    check(table.str().find("x | int | 0") != std::string::npos, "tabela imprimivel");
    check(tree.str().find("tipo=int simbolo=0") != std::string::npos, "AST anotada imprimivel");
    check(before == bd1::ast_to_string(*f.parsed.ast), "AST original preservada");
}
}
int main() {
    test_types(); test_scopes(); test_control(); test_robot_commands(); test_pending_and_output();
    if (failures) return 1;
    std::cout << "todos os testes semanticos passaram\n";
}
