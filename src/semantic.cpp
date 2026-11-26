#include "r2d2/semantic.hpp"

#include <sstream>
#include <unordered_set>

namespace bd1 {
std::string_view type_name(ValueType type) {
    switch (type) {
        case ValueType::Integer: return "int";
        case ValueType::Boolean: return "bool";
        case ValueType::Error: return "erro";
    }
    return "erro";
}
namespace {
class Analysis {
    SemanticResult result;
    std::vector<std::size_t> active;
    int loops = 0;
    int switches = 0;

    void enter(const AstNode& node) {
        const auto id = result.scopes.size();
        result.scopes.push_back({id, active.empty() ? std::nullopt :
            std::optional<std::size_t>(active.back()), node.location});
        active.push_back(id);
    }
    void error(const AstNode& n, std::string code, std::string message) {
        result.diagnostics.push_back({std::move(code), std::move(message), n.location});
    }
    std::optional<std::size_t> find(std::string_view name) const {
        for (auto scope = active.rbegin(); scope != active.rend(); ++scope) {
            for (const auto& symbol : result.symbols) {
                if (symbol.scope == *scope && symbol.name == name) return symbol.id;
            }
        }
        return std::nullopt;
    }
    ValueType bind(const AstNode& n, std::string_view name) {
        const auto id = find(name);
        if (!id) {
            error(n, "E001", "variavel nao declarada: " + std::string(name));
            return ValueType::Error;
        }
        result.bindings[&n] = *id;
        return result.symbols[*id].type;
    }
    void require(const AstNode& n, ValueType actual, ValueType expected) {
        if (actual != ValueType::Error && expected != ValueType::Error && actual != expected) {
            error(n, "E003", "esperado " + std::string(type_name(expected)) +
                  ", obtido " + std::string(type_name(actual)));
        }
    }
    ValueType expression(const AstNode& n) {
        ValueType type = ValueType::Error;
        switch (n.kind) {
            case AstKind::IntegerLiteral: type = ValueType::Integer; break;
            case AstKind::BooleanLiteral:
            case AstKind::SensorCall: type = ValueType::Boolean; break;
            case AstKind::Identifier: type = bind(n, n.value); break;
            case AstKind::UnaryExpression: {
                const auto operand = expression(*n.children.at(0));
                const auto expected = n.value == "!" ? ValueType::Boolean : ValueType::Integer;
                require(n, operand, expected);
                if (operand == expected) type = expected;
                break;
            }
            case AstKind::BinaryExpression: {
                const auto left = expression(*n.children.at(0));
                const auto right = expression(*n.children.at(1));
                const bool equality = n.value == "==" || n.value == "!=";
                const bool logical = n.value == "&&" || n.value == "||";
                const bool comparison = n.value == "<" || n.value == "<=" ||
                    n.value == ">" || n.value == ">=";
                if (equality) {
                    if (left != ValueType::Error && right != ValueType::Error && left != right)
                        error(n, "E003", "igualdade exige operandos do mesmo tipo");
                    else if (left != ValueType::Error && right != ValueType::Error)
                        type = ValueType::Boolean;
                } else {
                    const auto expected = logical ? ValueType::Boolean : ValueType::Integer;
                    require(n, left, expected);
                    require(n, right, expected);
                    if (left == expected && right == expected)
                        type = logical || comparison ? ValueType::Boolean : ValueType::Integer;
                }
                break;
            }
            default: error(n, "E008", "no inesperado em expressao"); break;
        }
        result.types[&n] = type;
        return type;
    }
    void children(const AstNode& n) {
        for (const auto& child : n.children) statement(*child);
    }
    void clause(const AstNode& n, ValueType expected) {
        if (!n.children.empty()) require(n, expression(*n.children.front()), expected);
    }
    void statement(const AstNode& n) {
        switch (n.kind) {
            case AstKind::Mission: children(n); break;
            case AstKind::Block:
                enter(n); children(n); active.pop_back(); break;
            case AstKind::VariableDeclaration: {
                const auto separator = n.value.find(' ');
                const auto name = n.value.substr(separator + 1);
                const auto type = n.value.substr(0, separator) == "int" ?
                    ValueType::Integer : ValueType::Boolean;
                const auto previous = find(name);
                if (previous && result.symbols[*previous].scope == active.back()) {
                    error(n, "E002", "declaracao duplicada no mesmo escopo: " + name);
                } else {
                    const auto id = result.symbols.size();
                    result.symbols.push_back({id, name, type, active.back(), n.location,
                                               !n.children.empty()});
                    result.bindings[&n] = id;
                }
                result.types[&n] = type;
                if (!n.children.empty()) require(n, expression(*n.children.front()), type);
                break;
            }
            case AstKind::Assignment: {
                const auto separator = n.value.find(' ');
                const auto type = bind(n, n.value.substr(0, separator));
                const auto rhs = expression(*n.children.at(0));
                require(n, rhs, type);
                if (n.value.substr(separator + 1) != "=") {
                    require(n, type, ValueType::Integer);
                    require(n, rhs, ValueType::Integer);
                }
                result.types[&n] = type;
                break;
            }
            case AstKind::Update: {
                const auto type = bind(n, n.value.substr(0, n.value.size() - 2));
                require(n, type, ValueType::Integer);
                result.types[&n] = type;
                break;
            }
            case AstKind::Move: require(n, expression(*n.children.at(0)), ValueType::Integer); break;
            case AstKind::If:
                clause(*n.children.at(0), ValueType::Boolean);
                for (std::size_t i = 1; i < n.children.size(); ++i) children(*n.children[i]);
                break;
            case AstKind::While:
            case AstKind::DoWhile:
            case AstKind::Repeat:
                ++loops;
                for (const auto& part : n.children) {
                    if (part->value == "Body") children(*part);
                    else clause(*part, n.kind == AstKind::Repeat ? ValueType::Integer : ValueType::Boolean);
                }
                --loops;
                break;
            case AstKind::For:
                enter(n); ++loops;
                for (const auto& part : n.children) {
                    if (part->value == "Condition") clause(*part, ValueType::Boolean);
                    else children(*part);
                }
                --loops; active.pop_back(); break;
            case AstKind::Switch: {
                const auto selector = expression(*n.children.at(0)->children.at(0));
                enter(n); ++switches;
                bool has_default = false;
                std::unordered_set<std::string> labels;
                for (std::size_t i = 1; i < n.children.size(); ++i) {
                    const auto& section = *n.children[i];
                    std::size_t first = 0;
                    if (section.kind == AstKind::SwitchDefault) {
                        if (has_default) error(section, "E007", "default duplicado");
                        has_default = true;
                    } else {
                        const auto& label = *section.children.at(0)->children.at(0);
                        const auto type = expression(label);
                        require(label, type, selector);
                        const auto key = std::string(type_name(type)) + ":" + label.value;
                        if (!labels.insert(key).second) error(label, "E006", "case duplicado");
                        first = 1;
                    }
                    for (std::size_t j = first; j < section.children.size(); ++j)
                        statement(*section.children[j]);
                }
                --switches; active.pop_back(); break;
            }
            case AstKind::Break:
                if (!loops && !switches) error(n, "E004", "break fora de laco ou switch");
                break;
            case AstKind::Continue:
                if (!loops) error(n, "E005", "continue fora de laco");
                break;
            case AstKind::Return:
                for (const auto& child : n.children) expression(*child);
                break;
            case AstKind::TurnLeft:
            case AstKind::TurnRight:
            case AstKind::Stop: break;
            default: error(n, "E008", "no inesperado em comando"); break;
        }
    }
public:
    SemanticResult run(const AstNode& root) {
        // Policies are deliberately visible until manually validated with the user.
        result.pending.push_back({"P001", "regra de inicializacao e leitura antes de atribuicao pendente", root.location});
        result.pending.push_back({"P002", "regra de retorno de mission main pendente", root.location});
        statement(root);
        return std::move(result);
    }
};

void typed_node(const AstNode& n, const SemanticResult& r, std::ostream& out,
                const std::string& prefix, bool last, bool root) {
    if (!root) out << prefix << (last ? "`-- " : "|-- ");
    out << (n.kind == AstKind::Clause ? std::string_view(n.value) : ast_kind_name(n.kind));
    if (n.kind != AstKind::Clause && !n.value.empty()) out << ' ' << n.value;
    out << " [" << n.location.line << ':' << n.location.column << ']';
    if (const auto it = r.types.find(&n); it != r.types.end()) out << " tipo=" << type_name(it->second);
    if (const auto it = r.bindings.find(&n); it != r.bindings.end()) out << " simbolo=" << it->second;
    out << '\n';
    const auto next = root ? std::string{} : prefix + (last ? "    " : "|   ");
    for (std::size_t i = 0; i < n.children.size(); ++i)
        typed_node(*n.children[i], r, out, next, i + 1 == n.children.size(), false);
}
} // namespace

SemanticResult SemanticAnalyzer::analyze(const AstNode& root) const { return Analysis{}.run(root); }
std::string format_semantic_diagnostic(const SemanticDiagnostic& d) {
    std::ostringstream out;
    out << d.code << " [" << d.location.line << ':' << d.location.column << "]: " << d.message;
    return out.str();
}
void print_symbol_table(const SemanticResult& r, std::ostream& out) {
    out << "ESCOPOS\nid | pai | linha:coluna\n";
    for (const auto& s : r.scopes) {
        out << s.id << " | " << (s.parent ? std::to_string(*s.parent) : "-") << " | "
            << s.location.line << ':' << s.location.column << '\n';
    }
    out << "SIMBOLOS\nid | nome | tipo | escopo | declaracao | inicializador explicito\n";
    for (const auto& s : r.symbols)
        out << s.id << " | " << s.name << " | " << type_name(s.type) << " | " << s.scope
            << " | " << s.location.line << ':' << s.location.column << " | "
            << (s.explicit_initializer ? "sim" : "nao") << '\n';
}
void print_typed_ast(const AstNode& root, const SemanticResult& r, std::ostream& out) {
    typed_node(root, r, out, {}, true, true);
}
} // namespace bd1
