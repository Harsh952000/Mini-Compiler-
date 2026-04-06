#pragma once
/*
 * lexer.h — Tokenizer for MiniLang
 *
 * WHY A LEXER?
 * Source code is just a string. The compiler cannot work on raw characters —
 * it needs meaningful units called "tokens". The lexer breaks:
 *   "int x = 2 + 3 * 4;"
 * into:
 *   [INT] [IDENT:x] [ASSIGN] [NUM:2] [PLUS] [NUM:3] [STAR] [NUM:4] [SEMI]
 *
 * This is the first phase of every compiler — including LLVM's clang frontend.
 */

#include <string>
#include <vector>
#include <stdexcept>

// ── Token types ───────────────────────────────────────────────────────────────
enum class TokenType {
    // Literals
    NUMBER,         // 42, 3.14
    IDENT,          // variable names: x, result, counter

    // Keywords
    KW_INT,         // int
    KW_FLOAT,       // float
    KW_IF,          // if
    KW_ELSE,        // else
    KW_WHILE,       // while
    KW_RETURN,      // return
    KW_PRINT,       // print (builtin for demo)

    // Operators
    PLUS,           // +
    MINUS,          // -
    STAR,           // *
    SLASH,          // /
    PERCENT,        // %
    ASSIGN,         // =
    EQ,             // ==
    NEQ,            // !=
    LT,             // <
    GT,             // >
    LE,             // <=
    GE,             // >=
    AND,            // &&
    OR,             // ||
    NOT,            // !

    // Delimiters
    LPAREN,         // (
    RPAREN,         // )
    LBRACE,         // {
    RBRACE,         // }
    SEMI,           // ;
    COMMA,          // ,

    // Special
    END,            // end of input
};

// Convert token type to readable string (for debug/error messages)
std::string tokenTypeToString(TokenType t);

// ── Token struct ──────────────────────────────────────────────────────────────
struct Token {
    TokenType   type;
    std::string value;   // raw text ("42", "x", "+")
    int         line;    // for error reporting
    int         col;

    Token(TokenType t, std::string v, int l, int c)
        : type(t), value(std::move(v)), line(l), col(c) {}

    std::string toString() const;
};

// ── Lexer class ───────────────────────────────────────────────────────────────
class Lexer {
public:
    explicit Lexer(std::string source);

    // Tokenize entire source — returns all tokens including END
    std::vector<Token> tokenize();

private:
    std::string source_;
    size_t      pos_  = 0;
    int         line_ = 1;
    int         col_  = 1;

    char        current() const;
    char        peek(int offset = 1) const;
    void        advance();
    void        skipWhitespaceAndComments();

    Token       readNumber();
    Token       readIdentOrKeyword();
    Token       readOperatorOrDelimiter();

    Token       makeToken(TokenType t, const std::string& val) const;
};
