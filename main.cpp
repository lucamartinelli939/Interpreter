#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector> 

int main(int argc, char* argv[]) { //Verifica esistenza file in input 
    if(argc < 2) {
        std::cerr << "Error: missing input file" << "\n";
        return 1;
    }

    std::ifstream file(argv[1]); //tento apeertura file  
    if(!file.is_open()) {
        std::cerr << "Error: Cannot open file " << argv[1] << "\n";
        return 1;
    }

    //Leggo il file in una stringa 
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string code = buffer.str();

    // Analisi lessicale: Lexer 
    Lexer lexer(code);
    std::vector<Token> tokens;
    try {
        Token tok;
        do {
            tok = lexer.nextToken();
            tokens.push_back(tok);
        } while(tok.type != TokenType::EndOfFile); //Prendo token fino a EOF
    } catch(const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n"; //Errori lesiscali 
        return 1;
    }

    // Parsing 
    try {
        Parser parser(tokens);
        auto program = parser.parse();

        // Interpreta l'ast generato 
        Interpreter interp;
        interp.run(program.get());
    } catch(const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
