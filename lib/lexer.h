#pragma once

#include <iostream>
#include <variant>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <cctype>
#include <unordered_map>
#include <limits>

enum TokenType {
    PLUS, MINUS, MUL, DIV, REM, POWER,
    NUMBER, STRING,
    LPAREN, RPAREN, LSQBRACKET, RSQBRACKET, COMMA, COLON, LINE_BREAK,
    BREAK, RETURN, CONTINUE,
    FUNCTION_WORD, WHILE, IF, FOR, ELSE, ELSE_IF, IN, THEN,
    END_FUNCTION, END_WHILE, END_IF, END_FOR,
    ASSIGN, PLUSASSIGN, MINUSASSIGN, MULASSIGN, DIVASSIGN, REMASSIGN, POWERASSIGN,
    EQUAL, UNEQUAL, LESS, GREATER, LOE, GOE,
    AND, OR, NOT,
    ID,
    NIL,
    EOF_TYPE,
};

using TokenValueType = std::variant<std::monostate,
                                    double,
                                    std::string>;
struct TokenValue {
    TokenValueType data;

    template <typename T>
    explicit TokenValue(T&& value) 
    : data(std::forward<T>(value))
    {}
};

struct Token {
    TokenType type;
    TokenValue value;

    template <typename T>
    Token (TokenType input_type, T&& input_value) 
    : type(input_type)
    , value(TokenValue(std::forward<T>(input_value)))
    {}
};

class Lexer {
private:
    std::string programm_;
    size_t cur_pos_;
    std::optional<Token> cur_token_;
    char cur_char_;
    size_t cur_line_ = 1;
public:
    Lexer(const std::string& programm) 
    : programm_(programm)
    , cur_pos_(0)
    , cur_token_(std::nullopt)
    , cur_char_((programm.size() > 0) ? programm[0] : 0)
    {}

    Lexer(std::string&& programm) 
    : programm_(std::move(programm))
    , cur_pos_(0)
    , cur_token_(std::nullopt)
    , cur_char_((programm_.size() > 0) ? programm_[0] : 0)
    {}

    void error(const std::string& err = "Grammar error") {
        throw std::runtime_error("Line " + std::to_string(cur_line_) + ": " + err);
    }

    void go_to_next();
    void jump_to(int a);
    bool next_is(char a);
    bool next_are(int num, const std::string& a);
    void skip_whitespaces();
    void skip_comments();
    double number();
    std::string string();
    Token id();
    Token get_next_token();
};