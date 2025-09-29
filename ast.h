#pragma once //per evitare inclusioni multiple
#include <memory> //smart pointer evito errori di gestione di memoria
#include <string>
#include <utility> //std::move
#include <vector>


class Visitor;


class ASTNode {
public:
    virtual ~ASTNode() = default; //distruttore virtuale 
    virtual void accept(Visitor* visitor) = 0; // accept visitor pattern
};

class Expression : public ASTNode {
public:
    virtual ~Expression() = default; // ovverride per expression
};

class Statement : public ASTNode {
public:
    virtual ~Statement() = default; // ovverride per statement
};

// inheritance per i vari nodi dell'AST
class NumberExpr : public Expression {
public:
    int64_t value;
    explicit NumberExpr(int64_t val) : value(val) {} //costruttore 
    void accept(Visitor* visitor) override; //override accept 
};

class BooleanExpr : public Expression { 
public:
    bool value;
    explicit BooleanExpr(bool val) : value(val) {} 
    void accept(Visitor* visitor) override;
};

class IdentifierExpr : public Expression {
public:
    std::string name;
    explicit IdentifierExpr(const std::string& n) : name(n) {}
    void accept(Visitor* visitor) override;
};

class IndexExpr : public Expression {
public:
    std::string name;
    std::unique_ptr<Expression> index;
    IndexExpr(const std::string& n, std::unique_ptr<Expression> idx)
        : name(n), index(std::move(idx)) {}
    void accept(Visitor* visitor) override;
};

class BinaryOpExpr : public Expression {
public:
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
    std::string op;

    BinaryOpExpr(std::unique_ptr<Expression> l, const std::string& o,
                 std::unique_ptr<Expression> r)
        : left(std::move(l)), right(std::move(r)), op(o) {}
    void accept(Visitor* visitor) override;
};

class UnaryOpExpr : public Expression {
public:
    std::string op;
    std::unique_ptr<Expression> operand;

    UnaryOpExpr(const std::string& o, std::unique_ptr<Expression> expr)
        : op(o), operand(std::move(expr)) {}
    void accept(Visitor* visitor) override;
};

// inheritance per i vari statement
class AssignmentStmt : public Statement {
public:
    std::string varName;
    std::unique_ptr<Expression> index; // nullptr se simple assignment
    std::unique_ptr<Expression> value; //valore da segnare 

    AssignmentStmt(const std::string& name, std::unique_ptr<Expression> idx, //costruttore
                   std::unique_ptr<Expression> val)
        : varName(name), index(std::move(idx)), value(std::move(val)) {}
    void accept(Visitor* visitor) override; 
};

class ListInitStmt : public Statement {
public:
    std::string varName;
    explicit ListInitStmt(const std::string& name) : varName(name) {}
    void accept(Visitor* visitor) override;
};

class AppendStmt : public Statement {
public:
    std::string listName;
    std::unique_ptr<Expression> value;

    AppendStmt(const std::string& name, std::unique_ptr<Expression> val)
        : listName(name), value(std::move(val)) {}
    void accept(Visitor* visitor) override;
};

class PrintStmt : public Statement {
public:
    std::unique_ptr<Expression> value;
    explicit PrintStmt(std::unique_ptr<Expression> val) : value(std::move(val)) {}
    void accept(Visitor* visitor) override;
};

class BreakStmt : public Statement {
public:
    void accept(Visitor* visitor) override;
};

class ContinueStmt : public Statement {
public:
    void accept(Visitor* visitor) override;
};

class IfStmt : public Statement {
public:
    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> thenBlock;
    std::vector<std::pair<std::unique_ptr<Expression>,
                          std::vector<std::unique_ptr<Statement>>>> elifBlocks;
    std::vector<std::unique_ptr<Statement>> elseBlock;

    void accept(Visitor* visitor) override;
};

class WhileStmt : public Statement {
public:
    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> body;

    WhileStmt(std::unique_ptr<Expression> cond,
              std::vector<std::unique_ptr<Statement>> b)
        : condition(std::move(cond)), body(std::move(b)) {}
    void accept(Visitor* visitor) override;
};

class Program : public ASTNode {
public:
    std::vector<std::unique_ptr<Statement>> statements;
    void accept(Visitor* visitor) override;
};

//Inerfaccia del visitor
class Visitor {
public:
    virtual ~Visitor() = default;

    virtual void visitProgram(Program* node) = 0;
    virtual void visitNumberExpr(NumberExpr* node) = 0;
    virtual void visitBooleanExpr(BooleanExpr* node) = 0;
    virtual void visitIdentifierExpr(IdentifierExpr* node) = 0;
    virtual void visitIndexExpr(IndexExpr* node) = 0;
    virtual void visitBinaryOpExpr(BinaryOpExpr* node) = 0;
    virtual void visitUnaryOpExpr(UnaryOpExpr* node) = 0;
    virtual void visitAssignmentStmt(AssignmentStmt* node) = 0;
    virtual void visitListInitStmt(ListInitStmt* node) = 0;
    virtual void visitAppendStmt(AppendStmt* node) = 0;
    virtual void visitPrintStmt(PrintStmt* node) = 0;
    virtual void visitBreakStmt(BreakStmt* node) = 0;
    virtual void visitContinueStmt(ContinueStmt* node) = 0;
    virtual void visitIfStmt(IfStmt* node) = 0;
    virtual void visitWhileStmt(WhileStmt* node) = 0;
};