#pragma once
#include "lexer.h"
#include "ast.h"
#include <memory>
#include <vector>
#include <string>

// Parser class
class Parser {
private:
    std::vector<Token> tokens;
    size_t current = 0;

    // Utility functions
    Token peek();
    Token previous();
    Token advance();
    bool isAtEnd();
    bool check(TokenType type);
    bool checkValue(const std::string& value);
    bool match(TokenType type);
    bool matchValue(const std::string& value);
    void consume(TokenType type, const std::string& message);
    void consumeValue(const std::string& value, const std::string& message);
    void error(const std::string& message);

    // Grammatica - statements
    std::unique_ptr<Statement> parseStatement();
    std::unique_ptr<Statement> parseSimpleStatement();
    std::unique_ptr<Statement> parseCompoundStatement();
    std::unique_ptr<Statement> parseIfStatement();
    std::unique_ptr<Statement> parseWhileStatement();
    std::vector<std::unique_ptr<Statement>> parseBlock();
    std::vector<std::unique_ptr<Statement>> parseStatements();

    // Grammatica - expressions 
    std::unique_ptr<Expression> parseExpression();
    std::unique_ptr<Expression> parseOr();
    std::unique_ptr<Expression> parseAnd();
    std::unique_ptr<Expression> parseEquality();
    std::unique_ptr<Expression> parseRelational();
    std::unique_ptr<Expression> parseNumExpr();
    std::unique_ptr<Expression> parseTerm();
    std::unique_ptr<Expression> parseUnary();
    std::unique_ptr<Expression> parseFactor();
    std::unique_ptr<Expression> parseLocation();

public:
    explicit Parser(const std::vector<Token>& tokenList);
    std::unique_ptr<Program> parse();
};