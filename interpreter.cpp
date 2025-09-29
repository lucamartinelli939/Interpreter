#include "interpreter.h"
#include <iostream>
#include <sstream>
#include <functional>
#include <cmath>


//Punto d'inizio dell'interprete
void Interpreter::run(Program* program) {
    if (!program) return;
    program->accept(this);
}

void Interpreter::visitProgram(Program* node) {
    exec(node->statements);
}

// Valuta un'espressione e ritorna il suo valore 
Value Interpreter::eval(Expression* expr) {
    expr->accept(this);
    return lastValue;
}

// Esegue una sequenza di statements in ordinee w
// Gestisce break e continue propagandole verso l'estern
void Interpreter::exec(const std::vector<std::unique_ptr<Statement>>& stmts) {
    for (const auto& stmt : stmts) {
        try {
            stmt->accept(this);
        } catch (const BreakException&) {
            throw; // Propaga l'eccezione Break al ciclo più esterno
        } catch (const ContinueException&) {
            throw; // Propaga l'eccezione Continue al ciclo più esterno
        }
    }
}

// Expression visitor
void Interpreter::visitNumberExpr(NumberExpr* node) {
    lastValue = static_cast<int64_t>(node->value);
}

void Interpreter::visitBooleanExpr(BooleanExpr* node) {
    lastValue = node->value;
}

void Interpreter::visitIdentifierExpr(IdentifierExpr* node) {
    auto it = env.find(node->name);
    if (it == env.end()) {
        throw std::runtime_error("Undefined variable '" + node->name + "'");
    }
    lastValue = it->second;
}

void Interpreter::visitIndexExpr(IndexExpr* node) {
    // Valuta l'indice e recupera il val da lista 
    auto idxValue = eval(node->index.get());
    int64_t index = asInt(idxValue);

    auto it = env.find(node->name);
    if (it == env.end()) {
        throw std::runtime_error("Undefined variable '" + node->name + "'");
    }
    const List& lst = asListConst(it->second, node->name);
    if (index < 0 || static_cast<size_t>(index) >= lst.size()) {
        throw std::runtime_error("Index out of range for list '" + node->name + "'");
    }
    lastValue = lst[static_cast<size_t>(index)];
}

static int64_t applyIntOp(const std::string& op, int64_t a, int64_t b) {
    if (op == "+") return a + b;
    if (op == "-") return a - b;
    if (op == "*") return a * b;
    if (op == "//") {
        if (b == 0) throw std::runtime_error("Division by zero");
        return a / b;
    }
    if (op == "/") {
        if (b == 0) throw std::runtime_error("Division by zero");
        return a / b;
    }
    throw std::runtime_error("Unsupported integer operator: " + op);
}

void Interpreter::visitBinaryOpExpr(BinaryOpExpr* node) {
    // Corto circuito per and/or valuta espfressione 
    if (node->op == "and") {
        Value l = eval(node->left.get());
        bool lb;
        if (std::holds_alternative<bool>(l)) lb = std::get<bool>(l); else throw std::runtime_error("Error: Expected boolean value"); // restituisce true se il valore attuale di v è di tipo T, altrimenti false
        if (!lb) { lastValue = false; return; }
        Value r = eval(node->right.get());
        if (!std::holds_alternative<bool>(r)) throw std::runtime_error("Error: Expected boolean value");
        lastValue = std::get<bool>(r);
        return;
    }
    if (node->op == "or") {
        Value l = eval(node->left.get());
        bool lb;
        if (std::holds_alternative<bool>(l)) lb = std::get<bool>(l); else throw std::runtime_error("Error: Expected boolean value");
        if (lb) { lastValue = true; return; }
        Value r = eval(node->right.get());
        if (!std::holds_alternative<bool>(r)) throw std::runtime_error("Error: Expected boolean value");
        lastValue = std::get<bool>(r);
        return;
    }

    // valuta sx e dx
    Value l = eval(node->left.get());
    Value r = eval(node->right.get());

    // uguaglianza e disuguaglianza supportano tutti i tipi
    if (node->op == "==" || node->op == "!=") {
        std::function<bool(const Value&, const Value&)> equals = [&](const Value& a, const Value& b) -> bool {
            if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b))
                return std::get<int64_t>(a) == std::get<int64_t>(b);
            if (std::holds_alternative<bool>(a) && std::holds_alternative<bool>(b))
                return std::get<bool>(a) == std::get<bool>(b);
            if (std::holds_alternative<List>(a) && std::holds_alternative<List>(b)) {
                const auto& la = std::get<List>(a);
                const auto& lb = std::get<List>(b);
                if (la.size() != lb.size()) return false;
                for (size_t i = 0; i < la.size(); ++i) {
                    if (!equals(la[i], lb[i])) return false;
                }
                return true;
            }
            return false; //tipi diversi non uguali
        };
        bool eq = equals(l, r);
        lastValue = (node->op == "==") ? eq : !eq;
        return;
    }

    // Operatori di confronto 
    if (node->op == "<" || node->op == "<=" || node->op == ">" || node->op == ">=") {
        int64_t a = asInt(l), b = asInt(r);
        if (node->op == "<") lastValue = (a < b);
        else if (node->op == "<=") lastValue = (a <= b);
        else if (node->op == ">") lastValue = (a > b);
        else lastValue = (a >= b);
        return;
    }

    // Arithmetic operators require integers
    if (node->op == "+" || node->op == "-" || node->op == "*" || node->op == "//" || node->op == "/") {
        int64_t a = asInt(l), b = asInt(r);
        lastValue = applyIntOp(node->op, a, b);
        return;
    }

    throw std::runtime_error("Error: Unsupported binary operator: " + node->op);
}

void Interpreter::visitUnaryOpExpr(UnaryOpExpr* node) {
    Value v = eval(node->operand.get());
    if (node->op == "not") {
        if (!std::holds_alternative<bool>(v)) throw std::runtime_error("Error: Expected boolean value");
        lastValue = !std::get<bool>(v);
        return;
    }
    if (node->op == "-") {
        lastValue = -asInt(v);
        return;
    }
    throw std::runtime_error("Error: Unsupported unary operator: " + node->op);
}

// ----- Statement visitors -----
void Interpreter::visitAssignmentStmt(AssignmentStmt* node) {
    Value rhs = eval(node->value.get());

    if (!node->index) {
        // Simple assignment
        env[node->varName] = rhs;
        return;
    }

    // Indexed assignment
    auto it = env.find(node->varName);
    if (it == env.end()) {
        throw std::runtime_error("Error: Undefined variable '" + node->varName + "'");
    }
    List& lst = asList(it->second, node->varName);
    int64_t idx = asInt(eval(node->index.get()));
    // Enforce non-negative index; tests show 0-based indexing like Python
    if (idx < 0 || static_cast<size_t>(idx) >= lst.size()) {
        throw std::runtime_error("Error: Index out of range for list '" + node->varName + "'");
    }
    // Forbid assigning a list into a list element (no lists of lists)
    if (std::holds_alternative<List>(rhs)) {
        throw std::runtime_error("Error: Liste di liste non ammesse");
    }
    lst[static_cast<size_t>(idx)] = rhs;
}

void Interpreter::visitListInitStmt(ListInitStmt* node) {
    env[node->varName] = List{};
}

void Interpreter::visitAppendStmt(AppendStmt* node) {
    auto it = env.find(node->listName);
    if (it == env.end()) {
        throw std::runtime_error("Error: Undefined variable '" + node->listName + "'");
    }
    List& lst = asList(it->second, node->listName);
    Value v = eval(node->value.get());
    // Forbid lists of lists
    if (std::holds_alternative<List>(v)) {
        throw std::runtime_error("Error: not allowed to append a list into a list");
    }
    lst.push_back(std::move(v));
}

void Interpreter::visitPrintStmt(PrintStmt* node) { // Valuta espressione e stampa il risultato
    Value v = eval(node->value.get());
    std::cout << toString(v) << std::endl;
}

void Interpreter::visitBreakStmt(BreakStmt*) { // Lancia eccezione break
    throw BreakException{};
}

void Interpreter::visitContinueStmt(ContinueStmt*) { // Lancia eccezione continue
    throw ContinueException{};
}

void Interpreter::visitIfStmt(IfStmt* node) { // Valuta condizione e esegue il blocco corrispondente
    if (asBool(eval(node->condition.get()))) {
        exec(node->thenBlock);
        return;
    }
    for (auto& pair : node->elifBlocks) {
        if (asBool(eval(pair.first.get()))) {
            exec(pair.second);
            return;
        }
    }
    if (!node->elseBlock.empty()) {
        exec(node->elseBlock);
    }
}

void Interpreter::visitWhileStmt(WhileStmt* node) {
    while (asBool(eval(node->condition.get()))) {
        try {
            exec(node->body);
        } catch (const ContinueException&) {
            continue; // prosegui con la prossima iterazione
        } catch (const BreakException&) {
            break; // esci dal ciclo
        }
    }
}

// ----- Helpers -----
bool Interpreter::asBool(const Value& v) {
    if (std::holds_alternative<bool>(v)) return std::get<bool>(v);
    throw std::runtime_error("Error: Expected boolean value");
}

int64_t Interpreter::asInt(const Value& v) {
    if (std::holds_alternative<int64_t>(v)) return std::get<int64_t>(v);
    throw std::runtime_error("Error: Expected integer value");
}

List& Interpreter::asList(Value& v, const std::string& nameForError) {
    if (!std::holds_alternative<List>(v)) {
        throw std::runtime_error("Error: Variable '" + nameForError + "' is not a list");
    }
    return std::get<List>(v);
}

const List& Interpreter::asListConst(const Value& v, const std::string& nameForError) {
    if (!std::holds_alternative<List>(v)) {
        throw std::runtime_error("Error: Variable '" + nameForError + "' is not a list");
    }
    return std::get<List>(v);
}

std::string Interpreter::toString(const Value& v) {
    if (std::holds_alternative<int64_t>(v)) return std::to_string(std::get<int64_t>(v));
    if (std::holds_alternative<bool>(v)) return std::get<bool>(v) ? "True" : "False";
    if (std::holds_alternative<List>(v)) {
        const auto& lst = std::get<List>(v);
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < lst.size(); ++i) {
            if (i) oss << ", ";
            oss << toString(lst[i]);
        }
        oss << "]";
        return oss.str();
    }
    return "<unknown>"; // errore sconosciuto non dovrebbe accadeere
}