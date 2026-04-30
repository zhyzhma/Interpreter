#include "lexer.h"

void Lexer::go_to_next() {
    cur_pos_++;
    if (cur_pos_ > programm_.size() - 1) {
        cur_char_ = 0;
    } else {
        cur_char_ = programm_[cur_pos_];
    }
}

void Lexer::jump_to(int a) {
    cur_pos_ += a;
    if (cur_pos_ > programm_.size() - 1) {
        cur_char_ = 0;
    } else {
        cur_char_ = programm_[cur_pos_];
    }
}

bool Lexer::next_is(char a) {
    if (cur_pos_ + 1 >= programm_.size()) {
        return false;
    }
    return programm_[cur_pos_ + 1] == a;
}

bool Lexer::next_are(int num, const std::string& a) {
    if (cur_pos_ + num >= programm_.size()) {
        return false;
    }
    for (int i = 1; i <= num; ++i) {
        if (programm_[cur_pos_ + i] != a[i - 1]) {
            return false;
        }
    }
    return true;
}

void Lexer::skip_whitespaces() {
    while (cur_pos_ < programm_.size() && cur_char_ != '\n' && std::isspace(cur_char_)) {
        go_to_next();
    }
}

void Lexer::skip_comments() {
    while (cur_char_ != '\n') {
        go_to_next();
    }
}

double Lexer::number() {
    std::string result = "";
    size_t pos = 0;
    double value = 0;
    if ('0' <= cur_char_ <= '9') {
        try {
            value = std::stod(programm_.substr(cur_pos_), &pos);
        } catch (const std::out_of_range& ex) {
            error("Number is out of range");
        }
        cur_pos_ += pos;
        cur_char_ = programm_[cur_pos_];
    } else {
        error("Invalid syntax: " + result + " is not a number");
    }
    return value;
}

std::string Lexer::string() {
    std::string result = "";
    size_t pos = 0;
    go_to_next();
    while (cur_char_ != '"') {
        if (cur_char_ == 0) {
            error("The string doesn't have a closing quote");
        }
        if (cur_char_ == '\\') {
            go_to_next();
            if (cur_char_ == 'n') {
                result += '\n';
            } else if (cur_char_ == 'b') {
                result += '\b';
            } else if (cur_char_ == 'r') {
                result += '\r';
            } else if (cur_char_ == 't') {
                result += '\t';
            } else if (cur_char_ == '\"') {
                result += '\"';
            } else if (cur_char_ == '\'') {
                result += '\'';
            }  else if (cur_char_ == '\\') {
                result += '\\';
            } else if (cur_char_ == 'f') {
                result += '\f';
            } else if (cur_char_ == 'e') {
                result += '\e';
            } else if (cur_char_ == 'a') {
                result += '\a';
            } else if (cur_char_ == 'v') {
                result += '\v';
            } else if (cur_char_ == 'x') {
                std::string number = "";
                go_to_next();
                while (std::isxdigit(static_cast<unsigned char>(cur_char_))) {
                    number += cur_char_;
                    go_to_next();
                }
                jump_to(-1);
                unsigned int num;
                std::stringstream ss;
                ss << std::hex << number;
                ss >> num;
                result += static_cast<char>(num);
            } else if (cur_char_ >= '0' && cur_char_ <= '7') {
                std::string str_num(1, cur_char_);
                go_to_next();
                for (int i = 0; i < 2; ++i) {
                    if (cur_char_ >= '0' && cur_char_ <= '7') {
                        str_num += cur_char_;
                        go_to_next();
                    } else {
                        break;
                    }
                }
                jump_to(-1);
                unsigned int num;
                std::stringstream ss;
                ss << std::hex << str_num;
                ss >> num;
                result += static_cast<char>(num);
            } else {
                error("Incorrect escape sequence: \\" + cur_char_);
            }     
        } else {
            result += cur_char_;
        }
        go_to_next();
    }
    go_to_next();
    return result;
}

Token Lexer::id() {
    std::string result;
    while (std::isalnum(cur_char_) || cur_char_ == '_') {
        result += cur_char_;
        go_to_next();
    }
    
    if (result == "true") {
        return Token(NUMBER, 1.0);
    } else if (result == "false") {
        return Token(NUMBER, 0.0);
    } else if (result == "inf") {
        return Token(NUMBER, std::numeric_limits<double>::infinity());
    } else if (result == "neginf") {
        return Token(NUMBER, std::numeric_limits<double>::infinity() * -1);
    } else if (result == "return") {
        return Token(RETURN, std::monostate{});
    } else if (result == "continue") {
        return Token(CONTINUE, std::monostate{});
    } else if (result == "in") {
        return Token(IN, std::monostate{});
    } else if (result == "then") {
        return Token(THEN, std::monostate{});
    } else if (result == "break") {
        return Token(BREAK, std::monostate{});
    } else if (result == "nil") {
        return Token(NIL, std::monostate{});
    } else if (result == "and") {
        return Token(AND, std::monostate{});
    } else if (result == "or") {
        return Token(OR, std::monostate{});
    } else if (result == "not") {
        return Token(NOT, std::monostate{});
    } else if (result == "function") {
        return Token(FUNCTION_WORD, std::monostate{}); 
    } else if (result == "while") {
        return Token(WHILE, std::monostate{});
    } else if (result == "if") {
        return Token(IF, std::monostate{});
    } else if (result == "for") {
        return Token(FOR, std::monostate{});
    } else if (result == "else") {
        if ((cur_char_ == ' ') && next_are(2, "if")) {
            jump_to(3);
            return Token(ELSE_IF, std::monostate{});
        }
        return Token(ELSE, std::monostate{});
    } else if (result == "end") {
        if (cur_char_ == ' ') {
            if (next_are(8, "function")) {
                jump_to(9);
                return Token(END_FUNCTION, std::monostate{});
            } else if (next_are(5, "while")) {
                jump_to(6);
                return Token(END_WHILE, std::monostate{});
            } else if (next_are(2, "if")) {
                jump_to(3);
                return Token(END_IF, std::monostate{});
            } else if (next_are(3, "for")) {
                jump_to(4);
                return Token(END_FOR, std::monostate{});
            }
        }
        return Token(ID, result);
    } else {
        return Token(ID, result);
    }
}

Token Lexer::get_next_token() {
    while (cur_pos_ < programm_.size()) {
        if ((cur_char_ == '/') && (cur_pos_ + 1 < programm_.size()) 
                               && programm_[cur_pos_ + 1] == '/') {
            skip_comments();
        } else if (cur_char_ == '\n') {
            go_to_next();
            cur_line_++;
            return Token(LINE_BREAK, std::monostate{});
        } else if (std::isspace(cur_char_)) {
            skip_whitespaces();
        } else if (('0' <= cur_char_) && (cur_char_ <= '9')) {
            return Token(NUMBER, number());
        } else if (std::isalpha(cur_char_)) {
            return id();
        } else if (cur_char_ == '+') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(PLUSASSIGN, std::monostate{});
            }
            return Token(PLUS, std::monostate{});
        } else if (cur_char_ == '-') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(MINUSASSIGN, std::monostate{});
            }
            return Token(MINUS, std::monostate{});
        } else if (cur_char_ == '*') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(MULASSIGN, std::monostate{});
            }
            return Token(MUL, std::monostate{});
        } else if (cur_char_ == '/') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(DIVASSIGN, std::monostate{});
            }
            return Token(DIV, std::monostate{});
        } else if (cur_char_ == '%') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(REMASSIGN, std::monostate{});
            }
            return Token(REM, std::monostate{});
        } else if (cur_char_ == '^') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(POWERASSIGN, std::monostate{});
            }
            return Token(POWER, std::monostate{});
        } else if (cur_char_ == '(') {
            go_to_next();
            return Token(LPAREN, std::monostate{});
        } else if (cur_char_ == ')') {
            go_to_next();
            return Token(RPAREN, std::monostate{});
        } else if (cur_char_ == '[') {
            go_to_next();
            return Token(LSQBRACKET, std::monostate{});
        } else if (cur_char_ == ']') {
            go_to_next();
            return Token(RSQBRACKET, std::monostate{});
        } else if (cur_char_ == ',') {
            go_to_next();
            return Token(COMMA, std::monostate{});
        } else if (cur_char_ == ':') {
            go_to_next();
            return Token(COLON, std::monostate{});
        } else if (cur_char_ == '<') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(LOE, std::monostate{});
            }
            return Token(LESS, std::monostate{}); 
        } else if (cur_char_ == '>') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(GOE, std::monostate{});
            }
            return Token(GREATER, std::monostate{});
        } else if (cur_char_ == '=') {
            go_to_next();
            if (cur_char_ == '=') {
                go_to_next();
                return Token(EQUAL, std::monostate{});
            }
            return Token(ASSIGN, std::monostate{});
        } else if (cur_char_ == '!' && next_is('=')) {
            jump_to(2);
            return Token(UNEQUAL, std::monostate{});
        } else if (cur_char_ == '"') {
            return Token(STRING, string());
        } else {
            error("Didn't expect \"" + std::string(1, cur_char_) + "\" symbol here");
        }
    }
    return Token(EOF_TYPE, std::monostate{});
}