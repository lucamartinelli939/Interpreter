#include "ast.h"

// Implementazione visitor accept 
void NumberExpr::accept(Visitor* visitor) { visitor->visitNumberExpr(this); }
void BooleanExpr::accept(Visitor* visitor) { visitor->visitBooleanExpr(this); }
void IdentifierExpr::accept(Visitor* visitor) { visitor->visitIdentifierExpr(this); }
void IndexExpr::accept(Visitor* visitor) { visitor->visitIndexExpr(this); }
void BinaryOpExpr::accept(Visitor* visitor) { visitor->visitBinaryOpExpr(this); }
void UnaryOpExpr::accept(Visitor* visitor) { visitor->visitUnaryOpExpr(this); }
void AssignmentStmt::accept(Visitor* visitor) { visitor->visitAssignmentStmt(this); }
void ListInitStmt::accept(Visitor* visitor) { visitor->visitListInitStmt(this); }
void AppendStmt::accept(Visitor* visitor) { visitor->visitAppendStmt(this); }
void PrintStmt::accept(Visitor* visitor) { visitor->visitPrintStmt(this); }
void BreakStmt::accept(Visitor* visitor) { visitor->visitBreakStmt(this); }
void ContinueStmt::accept(Visitor* visitor) { visitor->visitContinueStmt(this); }
void IfStmt::accept(Visitor* visitor) { visitor->visitIfStmt(this); }
void WhileStmt::accept(Visitor* visitor) { visitor->visitWhileStmt(this); }
void Program::accept(Visitor* visitor) { visitor->visitProgram(this); }