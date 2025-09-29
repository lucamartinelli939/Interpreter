#include "parser.h"
#include <stdexcept>
#include <sstream>

//Costruttore del parser
Parser::Parser(const std::vector<Token>& tokenList) : tokens(tokenList) {}

Token Parser::peek() { //ritorno il token corrente (non consumo)
    return tokens[current];
}

Token Parser::previous() { //ritorno il token precedente (già consumato)
    return tokens[current - 1];
}

Token Parser::advance() { //ritorno il token corrente e avanzo
    if (!isAtEnd()) current++;
    return previous();
}

bool Parser::isAtEnd() { //verifico se fine efile 
    return peek().type == TokenType::EndOfFile;
}

bool Parser::check(TokenType type) { //verifico che il tipo sia corretto 
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::checkValue(const std::string& value) { //verifico che valore corretto
    if (isAtEnd()) return false;
    return peek().value == value;
}

bool Parser::match(TokenType type) { //tipo corrispionde 
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::matchValue(const std::string& value) { //valore corrisponde
    if (checkValue(value)) {
        advance();
        return true;
    }
    return false;
}

void Parser::consume(TokenType type, const std::string& message) { //consumo se corrisponde 
    if (check(type)) {
        advance();
        return;
    }
    error(message);
}

void Parser::consumeValue(const std::string& value, const std::string& message) { //consumo se corrisponde
    if (checkValue(value)) {
        advance();
        return;
    }
    error(message);
}

void Parser::error(const std::string& message) { //gestione degli errori
    std::stringstream ss;
    ss << message << " at line " << peek().line;
    throw std::runtime_error(ss.str());
}

// GRAMMATICA: <program> → <stmts> endmarker
std::unique_ptr<Program> Parser::parse() {
    auto program = std::make_unique<Program>(); //smart pointers 
    program->statements = parseStatements();

    // Salto eventuali newline in eccesso
    while (match(TokenType::Newline)) {
        // Consumo il token
    }

    // Controlle se EOF
    Token currentToken = peek();
    if (currentToken.type != TokenType::EndOfFile) {
        std::stringstream ss;
        ss << "Error: Expected end of file, but found token of type "
           << static_cast<int>(currentToken.type) << " with value '"
           << currentToken.value << "' at line " << currentToken.line
           << ", column " << currentToken.column;
        throw std::runtime_error(ss.str());
    }

    // Consumo EOF token
    advance();

    return program;
}



// GRAMMATICA: <stmts> → <stmt> <stmts> | ε
std::vector<std::unique_ptr<Statement>> Parser::parseStatements() {
    std::vector<std::unique_ptr<Statement>> stmts;
    
    while (!isAtEnd() && !check(TokenType::Dedent)) {
        // Skip empty lines
        if (match(TokenType::Newline)) continue;
        
        auto stmt = parseStatement();
        if (stmt) {
            stmts.push_back(std::move(stmt));
        }
    }
    
    return stmts;
}

// GRAMMATICA: <stmt> → <compound_stmt> | <simple_stmt>
std::unique_ptr<Statement> Parser::parseStatement() {
    if (checkValue("if") || checkValue("while")) {
        return parseCompoundStatement();
    }
    return parseSimpleStatement();
}

/*GRAMMATICA: <simple_stmt> → <loc> = <expr> newline
                               | <id> = list() newline
                               | <id> . append ( <expr> ) newline
                               | break newline
                               | continue newline
                               | print ( <expr> ) newline
     Parse simple statement
*/
std::unique_ptr<Statement> Parser::parseSimpleStatement() {
    std::unique_ptr<Statement> stmt;
    
    if (checkValue("break")) {
        advance();
        stmt = std::make_unique<BreakStmt>();
    }
    else if (checkValue("continue")) {
        advance();
        stmt = std::make_unique<ContinueStmt>();
    }
    else if (checkValue("print")) {
        advance();
        consumeValue("(", "Error: Expected '(' after 'print'");
        auto expr = parseExpression();
        consumeValue(")", "Error: Expected ')' after expression");
        stmt = std::make_unique<PrintStmt>(std::move(expr));
    }
    else if (check(TokenType::Identifier)) {
        std::string name = advance().value;
        
        if (matchValue("=")) {
            if (checkValue("list")) {
                // List initialization: id = list()
                advance();
                consumeValue("(", "Error: Expected '(' after 'list'");
                consumeValue(")", "Error: Expected ')' after '('");
                stmt = std::make_unique<ListInitStmt>(name);
            } else {
                // Simple assignment: id = expr
                auto value = parseExpression();
                stmt = std::make_unique<AssignmentStmt>(name, nullptr, std::move(value));
            }
        }
        else if (matchValue("[")) {
            // Array assignment: id[expr] = expr
            auto index = parseExpression();
            consumeValue("]", "Error: Expected ']' after index");
            consumeValue("=", "Error: Expected '=' in assignment");
            auto value = parseExpression();
            stmt = std::make_unique<AssignmentStmt>(name, std::move(index), std::move(value));
        }
        else if (matchValue(".")) {
            // List append: id.append(expr)
            consumeValue("append", "Error: Expected 'append' after '.'");
            consumeValue("(", "Error: Expected '(' after 'append'");
            auto value = parseExpression();
            consumeValue(")", "Error: Expected ')' after expression");
            stmt = std::make_unique<AppendStmt>(name, std::move(value));
        }
        else {
            error("Error: Invalid statement");
        }
    }
    else {
        error("Error: Expected statement");
    }

    // escludo ; richiedo new line dopo istruzione
    consume(TokenType::Newline, "Error: Expected newline after statement");
    return stmt;
}

// GRAMMATICA: <compound_stmt> → <if_stmt> | <while_stmt>
// Parse compound statement
std::unique_ptr<Statement> Parser::parseCompoundStatement() {
    if (checkValue("if")) {
        return parseIfStatement();
    }
    else if (checkValue("while")) {
        return parseWhileStatement();
    }
    error("Error:Expected compound statement");
    return nullptr;
}

/* GRAMMATICA: <if_stmt> → if <expr> : <block>
                       | if <expr> : <block> <elif_block>
                       | if <expr> : <block> <else_block>
             <elif_block> → elif <expr> : <block>
                          | elif <expr> : <block> <elif_block>
                          | elif <expr> : <block> <else_block>
             <else_block> → else : <block>
    Parse if statement with elif and else blocks
 */ 
 std::unique_ptr<Statement> Parser::parseIfStatement() {
    auto ifStmt = std::make_unique<IfStmt>();
    
    // Parse if condition
    consumeValue("if", "Error: Expected 'if'");
    ifStmt->condition = parseExpression();
    consumeValue(":", "Error: Expected ':' after if condition");
    ifStmt->thenBlock = parseBlock();
    
    // Parse elif blocks
    while (checkValue("elif")) {
        advance();
        auto elifCondition = parseExpression();
        consumeValue(":", "Error: Expected ':' after elif condition");
        auto elifBlock = parseBlock();
        ifStmt->elifBlocks.push_back({std::move(elifCondition), std::move(elifBlock)});
    }
    
    // Parse else block
    if (checkValue("else")) {
        advance();
        consumeValue(":", "Error: Expected ':' after else");
        ifStmt->elseBlock = parseBlock();
    }
    
    return ifStmt;
}

// GRAMMATICA: <while_stmt> → while <expr> : <block>
// Parse while statement
std::unique_ptr<Statement> Parser::parseWhileStatement() {
    consumeValue("while", "Error: Expected 'while'");
    auto condition = parseExpression();
    consumeValue(":", "Error: Expected ':' after while condition");
    auto body = parseBlock();
    
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body));
}

// GRAMMATICA: <block> → newline indent <stmts> dedent
// Parse block: NEWLINE INDENT <stmts> DEDENT
std::vector<std::unique_ptr<Statement>> Parser::parseBlock() {
    consume(TokenType::Newline, "Error: Expected newline before block");
    consume(TokenType::Indent, "Error: Expected indentation for block");

    auto statements = parseStatements();

    consume(TokenType::Dedent, "Error: Expected dedent after block");
    
    return statements;
}

// GRAMMATICA: <expr> → <expr> or <join> | <join>
// Parse expression (lowest precedence): expr OR join
std::unique_ptr<Expression> Parser::parseExpression() {
    return parseOr();
}

// GRAMMATICA: <expr> → <expr> or <join> | <join>
// Parse OR expression: join OR join | join
std::unique_ptr<Expression> Parser::parseOr() {
    auto expr = parseAnd();
    
    while (checkValue("or")) {
        std::string op = advance().value;
        auto right = parseAnd();
        expr = std::make_unique<BinaryOpExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

// GRAMMATICA: <join> → <join> and <equality> | <equality>
// Parse AND expression: equality AND equality | equality
std::unique_ptr<Expression> Parser::parseAnd() {
    auto expr = parseEquality();
    
    while (checkValue("and")) {
        std::string op = advance().value;
        auto right = parseEquality();
        expr = std::make_unique<BinaryOpExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

// GRAMMATICA: <equality> → <equality> == <rel> | <equality> != <rel> | <rel>
// Parse equality: rel == rel | rel != rel | rel
std::unique_ptr<Expression> Parser::parseEquality() {
    auto expr = parseRelational();
    
    while (checkValue("==") || checkValue("!=")) {
        std::string op = advance().value;
        auto right = parseRelational();
        expr = std::make_unique<BinaryOpExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

// GRAMMATICA: <rel> → <numexpr> < <numexpr> | <numexpr> <= <numexpr>
//                   | <numexpr> >= <numexpr> | <numexpr> > <numexpr> | <numexpr>
// Parse relational: numexpr < numexpr | numexpr <= numexpr | etc.
std::unique_ptr<Expression> Parser::parseRelational() {
    auto expr = parseNumExpr();
    
    if (checkValue("<") || checkValue("<=") || 
        checkValue(">") || checkValue(">=")) {
        std::string op = advance().value;
        auto right = parseNumExpr();
        return std::make_unique<BinaryOpExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

// GRAMMATICA: <numexpr> → <numexpr> + <term> | <numexpr> - <term> | <term>
// Parse numerical expression: term + term | term - term | term
std::unique_ptr<Expression> Parser::parseNumExpr() {
    auto expr = parseTerm();
    
    while (checkValue("+") || checkValue("-")) {
        std::string op = advance().value;
        auto right = parseTerm();
        expr = std::make_unique<BinaryOpExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

// GRAMMATICA: <term> → <term> * <unary> | <term> // <unary> | <unary>
// Parse term: unary * unary | unary // unary | unary
std::unique_ptr<Expression> Parser::parseTerm() {
    auto expr = parseUnary();
    
    while (checkValue("*") || checkValue("//") || checkValue("/")) {
        std::string op = advance().value;
        auto right = parseUnary();
        expr = std::make_unique<BinaryOpExpr>(std::move(expr), op, std::move(right));
    }
    
    return expr;
}

// GRAMMATICA: <unary> → not <unary> | - <unary> | <factor>
// Parse unary: NOT unary | - unary | factor
std::unique_ptr<Expression> Parser::parseUnary() {
    if (checkValue("not")) {
        std::string op = advance().value;
        auto operand = parseUnary();
        return std::make_unique<UnaryOpExpr>(op, std::move(operand));
    }
    
    if (checkValue("-")) {
        std::string op = advance().value;
        auto operand = parseUnary();
        return std::make_unique<UnaryOpExpr>(op, std::move(operand));
    }
    
    return parseFactor();
}

// GRAMMATICA: <factor> → ( <expr> ) | <loc> | num | True | False
// Parse factor: (expr) | loc | num | True | False
std::unique_ptr<Expression> Parser::parseFactor() {
    // Parenthesized expression
    if (matchValue("(")) {
        auto expr = parseExpression();
        consumeValue(")", "Error: Expected ')' after expression");
        return expr;
    }
    
    // Boolean literals
    if (checkValue("True")) {
        advance();
        return std::make_unique<BooleanExpr>(true);
    }
    
    if (checkValue("False")) {
        advance();
        return std::make_unique<BooleanExpr>(false);
    }
    
    // Number literal
    if (check(TokenType::Number)) {
        std::string numStr = advance().value;
        int64_t value = std::stoll(numStr);
        return std::make_unique<NumberExpr>(value);
    }
    
    // Location (identifier or indexed access)
    if (check(TokenType::Identifier)) {
        return parseLocation();
    }
    
    error("Error: Expected expression");
    return nullptr;
}

// GRAMMATICA: <loc> → id | id [ <expr> ]
// Parse location: id | id[expr]
std::unique_ptr<Expression> Parser::parseLocation() {
    std::string name = advance().value;
    
    if (matchValue("[")) {
        auto index = parseExpression();
        consumeValue("]", "Error:Expected ']' after index");
        return std::make_unique<IndexExpr>(name, std::move(index));
    }
    
    return std::make_unique<IdentifierExpr>(name);
}