#ifndef R2D2_SEMANTIC_HPP
#define R2D2_SEMANTIC_HPP

#include <optional>
#include <unordered_map>
#include "r2d2/ast.hpp"

namespace bd1 {
enum class ValueType { Integer, Boolean, Error };
std::string_view type_name(ValueType type);

struct Symbol {
    std::size_t id;
    std::string name;
    ValueType type;
    std::size_t scope;
    SourceLocation location;
    bool explicit_initializer;
};
struct Scope {
    std::size_t id;
    std::optional<std::size_t> parent;
    SourceLocation location;
};
struct SemanticDiagnostic {
    std::string code;
    std::string message;
    SourceLocation location;
};
struct SemanticResult {
    std::vector<Symbol> symbols;
    std::vector<Scope> scopes;
    std::vector<SemanticDiagnostic> diagnostics;
    std::vector<SemanticDiagnostic> pending;
    // Node addresses remain valid only while the input AST is alive.
    std::unordered_map<const AstNode*, ValueType> types;
    std::unordered_map<const AstNode*, std::size_t> bindings;
    [[nodiscard]] bool success() const { return diagnostics.empty(); }
    [[nodiscard]] bool complete() const { return success() && pending.empty(); }
};
class SemanticAnalyzer {
public:
    [[nodiscard]] SemanticResult analyze(const AstNode& root) const;
};
std::string format_semantic_diagnostic(const SemanticDiagnostic& diagnostic);
void print_symbol_table(const SemanticResult& result, std::ostream& output);
void print_typed_ast(const AstNode& root, const SemanticResult& result,
                     std::ostream& output);
} // namespace bd1
#endif
