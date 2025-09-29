#pragma once //evita inclusioni multiple
#include <string>
#include <vector>
#include <stack> //stack per gestire indentazioni std lib
#include <unordered_set> //mappa hash per keywords, operatori e separatori

enum class TokenType { //Token accettati
    Number,
    Identifier,
    Keyword,
    BooleanOp,   
    Operator,
    Separator,
    Indent,
    Dedent,
    Newline,
    EndOfFile
};

struct Token { //Struttura del generico token
    TokenType type;
    std::string value;
    int line;
    int column;
};

class Lexer { 
private:
    std::string text;
    size_t pos = 0;
    int line = 1;
    int column = 1;
    std::stack<int> indentStack; //stack che gestusce indetnazioni
    std::vector<Token> pendingDedents; //vettore per accumulare dedentazioni

    std::unordered_set<std::string> keywords = { //keyword riservate
        "if","elif","else","while","continue","break","list","True","False"
    };

    std::unordered_set<std::string> booleanOps = { 
        "and","or","not"
    };

    std::unordered_set<std::string> operators = {
        "+","-","*","//","/","==","!=","<","<=",">",">=","="
    };

    std::unordered_set<char> separators = {
        ':','.', '(',')','[',']',';'
    };

    char peek(); //ritorno char, ma non avanzo
    char get(); //ritorno char e avanzo
    void skipWhitespace(); //gestione spazi e tab
    Token makeNumber(); //creazione token numerico
    Token makeIdentifierOrKeyword(); //creazione token id o keyword
    Token handleIndentation(); //gestione indentazione
    Token makeOperatorOrSeparator(); //creazione token operatore o separatore

public:
    Lexer(const std::string &src); //costruttore
    Token nextToken(); //restituisco il prossimo token 
};
