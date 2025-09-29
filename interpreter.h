#pragma once
#include "ast.h"
#include <unordered_map>
#include <variant>
#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
#include <cstdint>

// Define runtime Value as a recursive variant: int, bool, or list of Value
struct Value;
using List = std::vector<Value>;
struct Value : public std::variant<int64_t, bool, List> {
    using std::variant<int64_t, bool, List>::variant;
};

class Interpreter : public Visitor {
public:
    struct BreakException : public std::exception { const char* what() const noexcept override { return "break"; } };
    struct ContinueException : public std::exception { const char* what() const noexcept override { return "continue"; } };

    using Env = std::unordered_map<std::string, Value>;

    // Execute a program AST
    void run(Program* program);

    // Optionally inspect environment
    const Env& environment() const { return env; }

    // Visitor methods
    void visitProgram(Program* node) override;
    void visitNumberExpr(NumberExpr* node) override;
    void visitBooleanExpr(BooleanExpr* node) override;
    void visitIdentifierExpr(IdentifierExpr* node) override;
    void visitIndexExpr(IndexExpr* node) override;
    void visitBinaryOpExpr(BinaryOpExpr* node) override;
    void visitUnaryOpExpr(UnaryOpExpr* node) override;
    void visitAssignmentStmt(AssignmentStmt* node) override;
    void visitListInitStmt(ListInitStmt* node) override;
    void visitAppendStmt(AppendStmt* node) override;
    void visitPrintStmt(PrintStmt* node) override;
    void visitBreakStmt(BreakStmt* node) override;
    void visitContinueStmt(ContinueStmt* node) override;
    void visitIfStmt(IfStmt* node) override;
    void visitWhileStmt(WhileStmt* node) override;

private:
    Env env;

    // Expression evaluation entrypoint
    Value eval(Expression* expr);

    // Execute list of statements
    void exec(const std::vector<std::unique_ptr<Statement>>& stmts);

    // Temporary holder for visitor-returned expression values
    Value lastValue;

    // Helpers
    static bool asBool(const Value& v);
    static int64_t asInt(const Value& v);
    static List& asList(Value& v, const std::string& nameForError);
    static const List& asListConst(const Value& v, const std::string& nameForError);

    static std::string toString(const Value& v);
};