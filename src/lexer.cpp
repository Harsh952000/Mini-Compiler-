/*
 * lexer.cpp — Tokenizer implementation
 *
 * HOW IT WORKS:
 * We scan the source string character by character.
 * At each position we decide what token starts here based on the first char:
 *   digit      → number literal
 *   letter/_   → identifier or keyword
 *   +,-,*,...  → operator or delimiter
 *   whitespace → skip
 *   //         → skip rest of line (comment)
 */

#include "lexer.h"
#include <unordered_map>
#include <sstream>
#include <cctype>

// ── Keyword table ─────────────────────────────────────────────────────────────
// Using unordered_map for O(1) keyword lookup — same idea as LLVM's StringMap
static const std::unordered_map<std::string, TokenType> KEYWORDS = {
    {"int",    TokenType::KW_INT},
    {"float",  TokenType::KW_FLOAT},
    {"if",     TokenType::KW_IF},
    {"else",   TokenType::KW_ELSE},
    {"while",  TokenType::KW_WHILE},
    {"return", TokenType::KW_RETURN},
    {"print",  TokenType::KW_PRINT},
};

std::string tokenTypeToString(TokenType t) {
    switch (t) {
        case TokenType::NUMBER:  return "NUMBER";
        case TokenType::IDENT:   return "IDENT";
        case TokenType::KW_INT:  return "int";
        case TokenType::KW_FLOAT:return "float";
        case TokenType::KW_IF:   return "if";
        case TokenType::KW_ELSE: return "else";
        case TokenType::KW_WHILE:return "while";
        case TokenType::KW_RETURN:return "return";
        case TokenType::KW_PRINT:return "print";
        case TokenType::PLUS:    return "+";
        case TokenType::MINUS:   return "-";
        case TokenType::STAR:    return "*";
        case TokenType::SLASH:   return "/";
        case TokenType::PERCENT: return "%";
        case TokenType::ASSIGN:  return "=";
        case TokenType::EQ:      return "==";
        case TokenType::NEQ:     return "!=";
        case TokenType::LT:      return "<";
        case TokenType::GT:      return ">";
        case TokenType::LE:      return "<=";
        case TokenType::GE:      return ">=";
        case TokenType::AND:     return "&&";
        case TokenType::OR:      return "||";
        case TokenType::NOT:     return "!";
        case TokenType::LPAREN:  return "(";
        case TokenType::RPAREN:  return ")";
        case TokenType::LBRACE:  return "{";
        case TokenType::RBRACE:  return "}";
        case TokenType::SEMI:    return ";";
        case TokenType::COMMA:   return ",";
        case TokenType::END:     return "END";
    }
    return "?";
}

std::string Token::toString() const {
    return "[" + tokenTypeToString(type) + " '" + value +
           "' L" + std::to_string(line) + ":C" + std::to_string(col) + "]";
}

// ── Lexer implementation ──────────────────────────────────────────────────────

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

char Lexer::current() const {
    return pos_ < source_.size() ? source_[pos_] : '\0';
}

char Lexer::peek(int offset) const {
    size_t p = pos_ + offset;
    return p < source_.size() ? source_[p] : '\0';
}

void Lexer::advance() {
    if (pos_ < source_.size()) {
        if (source_[pos_] == '\n') { ++line_; col_ = 1; }
        else                        ++col_;
        ++pos_;
    }
}

void Lexer::skipWhitespaceAndComments() {
    while (pos_ < source_.size()) {
        // Skip whitespace
        if (std::isspace(current())) {
            advance();
        }
        // Skip line comments  //...
        else if (current() == '/' && peek() == '/') {
            while (current() != '\n' && current() != '\0') advance();
        }
        // Skip block comments  /* ... */
        else if (current() == '/' && peek() == '*') {
            advance(); advance();  // skip /*
            while (!(current() == '*' && peek() == '/') && current() != '\0') {
                advance();
            }
            if (current() != '\0') { advance(); advance(); }  // skip */
        }
        else break;
    }
}

Token Lexer::makeToken(TokenType t, const std::string& val) const {
    return Token(t, val, line_, col_);
}

Token Lexer::readNumber() {
    // Reads integer and float literals: 42, 3.14, 0
    int startLine = line_, startCol = col_;
    std::string val;
    while (std::isdigit(current())) { val += current(); advance(); }
    if (current() == '.' && std::isdigit(peek())) {
        val += current(); advance();
        while (std::isdigit(current())) { val += current(); advance(); }
    }
    return Token(TokenType::NUMBER, val, startLine, startCol);
}

Token Lexer::readIdentOrKeyword() {
    // Reads identifier or keyword: x, myVar, int, while, ...
    int startLine = line_, startCol = col_;
    std::string val;
    while (std::isalnum(current()) || current() == '_') {
        val += current(); advance();
    }
    // Check if it's a keyword
    auto it = KEYWORDS.find(val);
    TokenType type = (it != KEYWORDS.end()) ? it->second : TokenType::IDENT;
    return Token(type, val, startLine, startCol);
}

Token Lexer::readOperatorOrDelimiter() {
    int startLine = line_, startCol = col_;
    char c = current(); advance();

    // Two-character operators
    if (c == '=' && current() == '=') { advance(); return Token(TokenType::EQ,  "==", startLine, startCol); }
    if (c == '!' && current() == '=') { advance(); return Token(TokenType::NEQ, "!=", startLine, startCol); }
    if (c == '<' && current() == '=') { advance(); return Token(TokenType::LE,  "<=", startLine, startCol); }
    if (c == '>' && current() == '=') { advance(); return Token(TokenType::GE,  ">=", startLine, startCol); }
    if (c == '&' && current() == '&') { advance(); return Token(TokenType::AND, "&&", startLine, startCol); }
    if (c == '|' && current() == '|') { advance(); return Token(TokenType::OR,  "||", startLine, startCol); }

    // Single-character operators
    switch (c) {
        case '+': return Token(TokenType::PLUS,    "+", startLine, startCol);
        case '-': return Token(TokenType::MINUS,   "-", startLine, startCol);
        case '*': return Token(TokenType::STAR,    "*", startLine, startCol);
        case '/': return Token(TokenType::SLASH,   "/", startLine, startCol);
        case '%': return Token(TokenType::PERCENT, "%", startLine, startCol);
        case '=': return Token(TokenType::ASSIGN,  "=", startLine, startCol);
        case '<': return Token(TokenType::LT,      "<", startLine, startCol);
        case '>': return Token(TokenType::GT,      ">", startLine, startCol);
        case '!': return Token(TokenType::NOT,     "!", startLine, startCol);
        case '(': return Token(TokenType::LPAREN,  "(", startLine, startCol);
        case ')': return Token(TokenType::RPAREN,  ")", startLine, startCol);
        case '{': return Token(TokenType::LBRACE,  "{", startLine, startCol);
        case '}': return Token(TokenType::RBRACE,  "}", startLine, startCol);
        case ';': return Token(TokenType::SEMI,    ";", startLine, startCol);
        case ',': return Token(TokenType::COMMA,   ",", startLine, startCol);
        default:
            throw std::runtime_error(
                "Unknown character '" + std::string(1,c) +
                "' at line " + std::to_string(startLine));
    }
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        skipWhitespaceAndComments();
        if (pos_ >= source_.size()) {
            tokens.emplace_back(TokenType::END, "", line_, col_);
            break;
        }
        if (std::isdigit(current()))                    tokens.push_back(readNumber());
        else if (std::isalpha(current()) || current() == '_') tokens.push_back(readIdentOrKeyword());
        else                                            tokens.push_back(readOperatorOrDelimiter());
    }
    return tokens;
}
