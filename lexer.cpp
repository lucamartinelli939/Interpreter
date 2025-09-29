#include "lexer.h"
#include <cctype>
#include <stdexcept> //per errori runtime

Lexer::Lexer(const std::string &src) : text(src) { //costruttore 
    indentStack.push(0);
}

char Lexer::peek() { //Ritorno il carattere corrente (non consumo)
    return pos < text.size() ? text[pos] : '\0'; // op ternario, terminato il file --> EOF
}

char Lexer::get() { //Ritorno il carattere corrente (consumo)
    char c = peek();
    if(c == '\n') { line++; column = 1; } //se ho newline, aggiungo una linea e riporto sulla prima colonna 
    else column++;
    pos++; // avanzamento
    return c;
}

void Lexer::skipWhitespace() {
    //Salto eventuali carriage return prima di spazi/tab
    while (peek() == '\r') get();

    if (column != 1) { //Non inizio riga --> salto sia spazi che tab
        while (peek() == ' ' || peek() == '\t' || peek() == '\r') get(); // win carriage return (da saltare pure lui senno erroere)
    } else {
        while (peek() == '\t' || peek() == '\r') get(); //inizio riga --> salto solo i tab e carrige return 
    }
}


Token Lexer::makeNumber() { //Creazione del token numerico
    std::string num;
    int startCol = column;
    while (isdigit(peek())) num += get(); //continua finche' riconosce cifre
    // Accetta '0' oppure numeri senza leading zero
    if (num.empty()) {
        throw std::runtime_error("Error: Invalid number at line: " + std::to_string(line));
    }
    if (num.size() > 1 && num[0] == '0') {
        throw std::runtime_error("Error: Invalid number (leading zero) at line: " + std::to_string(line));
    }
    return {TokenType::Number, num, line, startCol}; 
}

Token Lexer::makeIdentifierOrKeyword() { //Creazione del token id o keyword
    std::string id;
    int startCol = column;
    // rinforzo condizione per l'id: [a-zA-Z][0-9a-zA-Z]* (no _)
    if (!(isalpha(peek()))) {
        throw std::runtime_error("Error: Invalid identifier at line: " + std::to_string(line));
    }
    id += get();
    while (isalnum(peek())) id += get();
    
    if (keywords.count(id)) return {TokenType::Keyword, id, line, startCol}; //caso particolare keyword
    if (booleanOps.count(id)) return {TokenType::BooleanOp, id, line, startCol}; //caso particolare booleano
    return {TokenType::Identifier, id, line, startCol};
}

Token Lexer::makeOperatorOrSeparator() { //Creazione token operatore o separatore
    int startCol = column;
    char c = get();
    
    //Gestione operatori a due caratteri
    if(c == '/' && peek() == '/') { get(); return {TokenType::Operator, "//", line, startCol}; }
    if(c == '=' && peek() == '=') { get(); return {TokenType::Operator, "==", line, startCol}; }
    if(c == '!' && peek() == '=') { get(); return {TokenType::Operator, "!=", line, startCol}; }
    if(c == '<' && peek() == '=') { get(); return {TokenType::Operator, "<=", line, startCol}; }
    if(c == '>' && peek() == '=') { get(); return {TokenType::Operator, ">=", line, startCol}; }

    std::string s(1, c); //gestione operatori a un carattere
    if(operators.count(s)) return {TokenType::Operator, s, line, startCol};
    if(separators.count(c)) return {TokenType::Separator, s, line, startCol};

    throw std::runtime_error("Error:Unknown operator at line: " + std::to_string(line)); //Op non riconosciuto
}

Token Lexer::handleIndentation() { //Gestore indentzione
    int countTabs = 0;
    int countSpaces = 0;
    // Conta TAB e SPAZI all'inizio riga
    while (peek() == '\t') { get(); countTabs++; }
    while (peek() == ' ')  { get(); countSpaces++; }

    // Skip any stray carriage returns before newline/EOF
    while (peek() == '\r') { get(); }

    // Se la riga è vuota (solo spazi/tab e poi newline), consumare newline e restituire NEWLINE
    if (peek() == '\n') {
        get();
        return {TokenType::Newline, "\\n", line, column};
    }
    // Se EOF, lascia che nextToken gestisca i dedent/EOF
    if (peek() == '\0') {
        return {TokenType::EndOfFile, "", line, column};
    }

    if (countSpaces % 4 != 0) {
        throw std::runtime_error("Error: Invalid indentation (spaces not multiple of 4) at line: " + std::to_string(line));
    }
    int totalIndent = countTabs + (countSpaces / 4);

    int topIndent = indentStack.top();
    if(totalIndent == topIndent) return nextToken();
    if(totalIndent > topIndent) {
        indentStack.push(totalIndent);
        return {TokenType::Indent, "", line, 1};
    } else {
        while(!indentStack.empty() && indentStack.top() > totalIndent) {
            indentStack.pop();
            pendingDedents.push_back({TokenType::Dedent, "", line, 1});
        }
        if(indentStack.top() != totalIndent) {
            throw std::runtime_error("Error: Invalid indentation at line: " + std::to_string(line));
        }
        Token dedent = pendingDedents.back();
        pendingDedents.pop_back();
        return dedent;
    }
}


Token Lexer::nextToken() {
    if(!pendingDedents.empty()) { //Controllo se sono rimasti dedent per tornare al primo livello di indentazone
        Token dedent = pendingDedents.back();
        pendingDedents.pop_back();
        return dedent;
    }

    // Gestisco newline per evitare ricorsioni
    if (peek() == '\n') { get(); return {TokenType::Newline, "\\n", line, column}; }

    // Gestisco EOF e genero i dedent rimanenti
    if (peek() == '\0') {
        if(indentStack.top() > 0) {
            while(indentStack.size() > 1) {
                indentStack.pop();
                pendingDedents.push_back({TokenType::Dedent, "", line, column});
            }
            if(!pendingDedents.empty()) {
                Token dedent = pendingDedents.back();
                pendingDedents.pop_back();
                return dedent;
            }
        }
        return {TokenType::EndOfFile, "", line, column};
    }

    //Verifico se inizio riga --> gestisco indentazione delle riga
    if (column == 1 && (peek() == ' ' || peek() == '\t' || (!indentStack.empty() && indentStack.top() > 0))) {
        return handleIndentation();
    }

    // Skip any carriage returns before other processing
    while (peek() == '\r') get();

    skipWhitespace(); //gestione spazi e tab

    char c = peek();
    if(c == '\0') { // EOF after skipping spaces
        if(indentStack.top() > 0) {
            while(indentStack.size() > 1) {
                indentStack.pop();
                pendingDedents.push_back({TokenType::Dedent, "", line, column});
            }
            if(!pendingDedents.empty()) {
                Token dedent = pendingDedents.back();
                pendingDedents.pop_back();
                return dedent;
            }
        }
        return {TokenType::EndOfFile, "", line, column};
    }

    if(c == '\n') { get(); return {TokenType::Newline, "\\n", line, column}; } 

    if(isdigit(c)) return makeNumber(); 
    if(isalpha(c) || c == '_') return makeIdentifierOrKeyword(); 

    return makeOperatorOrSeparator();
}

