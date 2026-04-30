#include "parser.h"

bool is_assign_oper(TokenType type) {
    switch(type) {
        case ASSIGN:
        case PLUSASSIGN:
        case MINUSASSIGN:
        case MULASSIGN:
        case DIVASSIGN:
        case REMASSIGN:
        case POWERASSIGN:
            return true;
        default:
            return false;
    }
}

bool is_comp_oper(TokenType type) {
    switch(type) {
        case EQUAL:
        case UNEQUAL:
        case LESS:
        case GREATER:
        case LOE:
        case GOE:
            return true;
        default:
            return false;
    }
}

std::string token_type_to_str(TokenType token) {
    switch (token) {

        case COMMA:         return ",";
        case COLON:         return ":";
        case LPAREN:        return "(";
        case RPAREN:        return ")";
        case LSQBRACKET:    return "[";
        case RSQBRACKET:    return "]";

        case ASSIGN:        return "=";
        case PLUSASSIGN:    return "+=";
        case MINUSASSIGN:   return "-=";
        case MULASSIGN:     return "*=";
        case DIVASSIGN:     return "/=";
        case REMASSIGN:     return "%=";
        case POWERASSIGN:   return "^=";
        
        case EQUAL:         return "==";
        case UNEQUAL:       return "!=";
        case LESS:          return "<";
        case GREATER:       return ">";
        case LOE:           return "<=";
        case GOE:           return ">=";
        
        case PLUS:          return "+";
        case MINUS:         return "-";
        case MUL:           return "*";
        case DIV:           return "/";
        case REM:           return "%";
        case POWER:         return "^";
        
        case AND:           return "and";
        case OR:            return "or";
        case NOT:           return "not";
        
        case NUMBER:        return "number";
        case STRING:        return "string";
        case BREAK:         return "break";
        case RETURN:        return "return";
        case CONTINUE:      return "continue";
        case FUNCTION_WORD: return "function";
        case WHILE:         return "while";
        case IF:            return "if";
        case FOR:           return "for";
        case ELSE:          return "else";
        case ELSE_IF:       return "else if";
        case IN:            return "in";
        case THEN:          return "then";
        case END_FUNCTION:  return "end function";
        case END_WHILE:     return "end while";
        case END_IF:        return "end if";
        case END_FOR:       return "end for";
        
        case LINE_BREAK:    return "line_break";
        case ID:            return "identifier";
        case NIL:           return "nil";
        case EOF_TYPE:      return "eof";
        
        default:
            return "undefined type";
    }
}

void Parser::eat(TokenType type) {
    if (cur_token_.type == type) {
        cur_token_ = lexer_.get_next_token();
    } else {
        error("Expected " + token_type_to_str(type) 
              + ", but got " + token_type_to_str(cur_token_.type));
    }
}

node_ptr Parser::empty() {
    return std::make_shared<NoOp>();
}

node_ptr Parser::parse() {
    auto root = std::make_shared<ProgramNode>();
    cur_token_ = lexer_.get_next_token();
    root->children = statement_list();
    return root;
}

std::vector<node_ptr> Parser::parse_statements_until(TokenType type) {
    std::vector<node_ptr> results;
    while (cur_token_.type == LINE_BREAK) {
        cur_line_++;
        eat(LINE_BREAK);
    }
    while (cur_token_.type != type) {
        if (cur_token_.type == EOF_TYPE) {
            error("Expected " + token_type_to_str(type) + " but reached the end of the file");
        }
        results.push_back(statement());

        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
    }
    return results;
}

std::vector<node_ptr> Parser::statement_list() {
    return parse_statements_until(EOF_TYPE);
}

std::vector<node_ptr> Parser::func_statement_list() {
    return parse_statements_until(END_FUNCTION);
}

std::vector<node_ptr> Parser::if_statement_list() {
    std::vector<node_ptr> results;
    while (cur_token_.type == LINE_BREAK) {
        cur_line_++;
        eat(LINE_BREAK);
    }
    while (cur_token_.type != END_IF && cur_token_.type != ELSE_IF
            && cur_token_.type != ELSE) {

        results.push_back(statement());

        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
    }
    return results;
}

std::vector<node_ptr> Parser::else_statement_list() {
    return parse_statements_until(END_IF);
}

std::vector<node_ptr> Parser::for_statement_list() {
    return parse_statements_until(END_FOR);
}

std::vector<node_ptr> Parser::while_statement_list() {
    return parse_statements_until(END_WHILE);
}

node_ptr Parser::statement() {
    if (cur_token_.type == FOR) {
        return for_cycle_statement();
    } else if (cur_token_.type == WHILE) {
        return while_cycle_statement();
    } else if (cur_token_.type == IF) {
        return condition_statement();
    } else if (cur_token_.type == BREAK) {
        return break_statement();
    } else if (cur_token_.type == CONTINUE) {
        return continue_statement();
    } else if (cur_token_.type == RETURN) {
        return return_statement();
    } else if (cur_token_.type == EOF_TYPE) {
        return empty();
    } else {
        return expr();
    }
}

node_ptr Parser::expr() {
    return assign_expr();
}

node_ptr Parser::function() {
    auto result = std::make_shared<FuncNode>();
    result->line = cur_line_;
    eat(FUNCTION_WORD);
    result->parameters = var_list();
    result->body = func_statement_list();
    eat(END_FUNCTION);
    return result;
}

node_ptr Parser::assign_expr() {
    auto left = or_component();
    if (is_assign_oper(cur_token_.type)) {
        TokenType oper = cur_token_.type;
        eat(oper);
        auto right = expr();
        auto result = std::make_shared<BinOpNode>();
        result->line = cur_line_;
        result->left = std::move(left);
        result->right = std::move(right);
        result->op = oper;
        return result;
    } else {
        return left;
    }
}

node_ptr Parser::or_component() {
    auto node = and_component();

    while (cur_token_.type == OR) {
        eat(OR);

        auto new_node = std::make_shared<BinOpNode>();
        new_node->line = cur_line_;
        new_node->left = std::move(node);
        new_node->op = OR;
        new_node->right = and_component();

        node = std::move(new_node);
    }
    return node;
}


node_ptr Parser::and_component() {
    auto node = not_component();

    while (cur_token_.type == AND) {
        eat(AND);

        auto new_node = std::make_shared<BinOpNode>();
        new_node->line = cur_line_;
        new_node->left = std::move(node);
        new_node->op = AND;
        new_node->right = not_component();

        node = std::move(new_node);
    }
    return node;
}

node_ptr Parser::not_component() {
   if (cur_token_.type == NOT) {
        eat(NOT);
        
        auto result = std::make_shared<UnaryNode>();
        result->line = cur_line_;
        result->op = NOT;
        result->operand = not_component();

        return result;
    } else {
        return comparison();
    }
}

node_ptr Parser::comparison() {
    auto node = sum();

    while (is_comp_oper(cur_token_.type)) {
        TokenType oper = cur_token_.type;
        cur_token_ = lexer_.get_next_token();

        auto new_node = std::make_shared<BinOpNode>();
        new_node->line = cur_line_;
        new_node->left = std::move(node);
        new_node->op = oper;
        new_node->right = sum();

        node = std::move(new_node);
    }
    return node;
}

node_ptr Parser::sum() {
    auto node = term();
    while ((cur_token_.type == PLUS) || (cur_token_.type == MINUS)) {
        TokenType oper = cur_token_.type;
        cur_token_ = lexer_.get_next_token();

        auto new_node = std::make_shared<BinOpNode>();
        new_node->line = cur_line_;
        new_node->left = std::move(node);
        new_node->op = oper;
        new_node->right = term();

        node = std::move(new_node);
    }
    return node;
}

node_ptr Parser::term() {
    auto node = factor();

    while ((cur_token_.type == MUL) || (cur_token_.type == DIV) 
            || (cur_token_.type == REM)) {
        TokenType oper = cur_token_.type;
        cur_token_ = lexer_.get_next_token();

        auto new_node = std::make_shared<BinOpNode>();
        new_node->line = cur_line_;
        new_node->left = std::move(node);
        new_node->op = oper;
        new_node->right = factor();

        node = std::move(new_node);
    }
    return node;
}

node_ptr Parser::factor() {
    if ((cur_token_.type == PLUS) || (cur_token_.type == MINUS)) {
        TokenType oper = cur_token_.type;
        cur_token_ = lexer_.get_next_token();

        auto result = std::make_shared<UnaryNode>();
        result->line = cur_line_;
        result->op = oper;
        result->operand = factor();

        return result;
    } else {
        return power();
    }
}

node_ptr Parser::power() {
    auto node = basic();

    while (cur_token_.type == POWER) {
        eat(POWER);

        auto new_node = std::make_shared<BinOpNode>();
        new_node->line = cur_line_;
        new_node->left = std::move(node);
        new_node->op = POWER;
        new_node->right = basic();

        node = std::move(new_node);
    }
    return node;
}

node_ptr Parser::basic() {
    if (cur_token_.type == NIL) {
        auto result = std::make_shared<NilNode>();
        result->line = cur_line_;
        eat(NIL);
        return result;
    } else if (cur_token_.type == NUMBER) {
        auto result = std::make_shared<NumNode>();
        result->line = cur_line_;
        result->value = std::get<double>(cur_token_.value.data);
        eat(NUMBER);
        return result;
    } else if (cur_token_.type == ID) {
        return variable_or_slice_or_func_call();
    } else if (cur_token_.type == LSQBRACKET) {
        return array_or_element();
    } else if (cur_token_.type == STRING) {
        return string();
    } else if (cur_token_.type == LPAREN) {
        eat(LPAREN);
        auto expression = expr();
        eat(RPAREN);
        if (auto d = dynamic_cast<LValueItemNode*>(expression.get())) {
            auto brackets = handle_lvalue_brackets(d->name);
            if (auto d2 = dynamic_cast<VarNode*>(brackets.get())) {
                return expression;
            } else if (auto d2 = dynamic_cast<LValueItemNode*>(brackets.get())) {
                for (auto& i : d2->index_vector) {
                    d->index_vector.push_back(std::move(i));
                }
                return expression;
            } else if (auto d3 = dynamic_cast<RValueItemNode*>(brackets.get())) {
                return brackets;
            }
        }
        return handle_rvalue_brackets(std::move(expression));
    } else if (cur_token_.type == FUNCTION_WORD) {
        node_ptr func = function();
        return handle_rvalue_brackets(std::move(func));
    } else {
        error();
    }
    return empty();
}

node_ptr Parser::handle_lvalue_brackets(const std::string& name) {
    auto var_node = std::make_shared<VarNode>();
    var_node->line = cur_line_;
    var_node->name = name;
    node_ptr callee = nullptr;
    std::shared_ptr<LValueItemNode> lvalue_node = nullptr;
    while ((cur_token_.type == LSQBRACKET) || (cur_token_.type == LPAREN)) {
        if (cur_token_.type == LSQBRACKET) {
            eat(LSQBRACKET);
            if (cur_token_.type == COLON) {
                auto slice_node = std::make_shared<SliceNode>();
                if (callee == nullptr && lvalue_node == nullptr) {
                    slice_node->callee = std::move(var_node);
                } else if (callee == nullptr && lvalue_node != nullptr){
                    slice_node->callee = std::move(lvalue_node);
                } else {
                    slice_node->callee = std::move(callee);
                }
                slice_node->line = cur_line_;
                slice_node->first = empty();
                eat(COLON);
                if (cur_token_.type == RSQBRACKET) {
                    slice_node->last = empty();
                } else {
                    slice_node->last = expr();
                }
                eat(RSQBRACKET);
                callee = std::move(slice_node);
            } else {
                auto expression = expr();
                if (cur_token_.type == COLON) {
                    auto slice_node = std::make_shared<SliceNode>();
                    if (callee == nullptr && lvalue_node == nullptr) {
                        slice_node->callee = std::move(var_node);
                    } else if (callee == nullptr && lvalue_node != nullptr){
                        slice_node->callee = std::move(lvalue_node);
                    } else {
                        slice_node->callee = std::move(callee);
                    }
                    slice_node->line = cur_line_;
                    slice_node->first = std::move(expression);
                    eat(COLON);
                    if (cur_token_.type == RSQBRACKET) {
                        slice_node->last = empty();
                    } else {
                        slice_node->last = expr();
                    }
                    eat(RSQBRACKET);
                    callee = std::move(slice_node);
                } else {
                    if (callee == nullptr) {
                        if (lvalue_node == nullptr) {
                            lvalue_node = std::make_shared<LValueItemNode>();
                            lvalue_node->line = cur_line_;
                            lvalue_node->name = name;
                            lvalue_node->index_vector.push_back(std::move(expression));
                        } else {
                            lvalue_node->index_vector.push_back(std::move(expression));
                        }
                        eat(RSQBRACKET);
                    } else {
                        auto rvalue_node = std::make_shared<RValueItemNode>();
                        rvalue_node->callee = std::move(callee);
                        rvalue_node->line = cur_line_;
                        rvalue_node->index = std::move(expression);
                        eat(RSQBRACKET);
                        callee = std::move(rvalue_node);
                    }
                }
            }
        } else if (cur_token_.type == LPAREN) {
            auto call_node = std::make_shared<CallNode>();

            call_node->line = cur_line_;
            if (callee == nullptr && lvalue_node == nullptr) {
                call_node->callee = std::move(var_node);
            } else if (callee == nullptr && lvalue_node != nullptr){
                call_node->callee = std::move(lvalue_node);
            } else {
                call_node->callee = std::move(callee);
            }
            call_node->arguments = arg_list();
            callee = std::move(call_node);
        }
    }   
    if (callee == nullptr && lvalue_node == nullptr) {
        callee = std::move(var_node);
    } else if (callee == nullptr && lvalue_node != nullptr) {
        callee = std::move(lvalue_node);
    }
    return callee;
}

node_ptr Parser::handle_rvalue_brackets(node_ptr&& node) {
    node_ptr callee = std::move(node);
    while ((cur_token_.type == LSQBRACKET) || (cur_token_.type == LPAREN)) {
        if (cur_token_.type == LSQBRACKET) {
            eat(LSQBRACKET);
            if (cur_token_.type == COLON) {
                auto slice_node = std::make_shared<SliceNode>();
                slice_node->callee = std::move(callee);
                slice_node->callee = std::move(callee);
                slice_node->line = cur_line_;
                slice_node->first = empty();
                eat(COLON);
                if (cur_token_.type == RSQBRACKET) {
                    slice_node->last = empty();
                } else {
                    slice_node->last = expr();
                }
                eat(RSQBRACKET);
                callee = std::move(slice_node);
            } else {
                auto expression = expr();
                if (cur_token_.type == COLON) {
                    auto slice_node = std::make_shared<SliceNode>();
                    slice_node->callee = std::move(callee);
                    slice_node->line = cur_line_;
                    slice_node->first = std::move(expression);
                    eat(COLON);
                    if (cur_token_.type == RSQBRACKET) {
                        slice_node->last = empty();
                    } else {
                        slice_node->last = expr();
                    }
                    eat(RSQBRACKET);
                    callee = std::move(slice_node);
                } else {
                    auto rvalue_node = std::make_shared<RValueItemNode>();
                    rvalue_node->callee = std::move(callee);
                    rvalue_node->line = cur_line_;
                    rvalue_node->index = std::move(expression);
                    eat(RSQBRACKET);
                    callee = std::move(rvalue_node);
                }
            }
        } else if (cur_token_.type == LPAREN) {
            auto call_node = std::make_shared<CallNode>();

            call_node->line = cur_line_;
            call_node->callee = std::move(callee);
            call_node->arguments = arg_list();
            callee = std::move(call_node);
        }
    }
    return callee;
}

node_ptr Parser::variable_or_slice_or_func_call() {
    if (cur_token_.type != ID) {
        error("Expected identifier, but got " + token_type_to_str(cur_token_.type));
    }
    std::string name = std::get<std::string>(cur_token_.value.data);
    eat(ID);
    return handle_lvalue_brackets(name);
}

node_ptr Parser::basic_array() {
    eat(LSQBRACKET);
    auto result = std::make_shared<ArrayNode>();
    result->line = cur_line_;
    if (cur_token_.type != RSQBRACKET) {
        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
        result->value.push_back(expr());
        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
        while (cur_token_.type == COMMA) {
            eat(COMMA);
            while (cur_token_.type == LINE_BREAK) {
                cur_line_++;
                eat(LINE_BREAK);
            }
            if (cur_token_.type == RSQBRACKET) {
                eat(RSQBRACKET);
                return result;
            }
            result->value.push_back(expr());
            while (cur_token_.type == LINE_BREAK) {
                cur_line_++;
                eat(LINE_BREAK);
            }
        }
    }
    eat(RSQBRACKET);
    return result;
}

node_ptr Parser::array_or_element() {
    auto node = basic_array();
    return handle_rvalue_brackets(std::move(node));
}

node_ptr Parser::string() {
    auto string_node = std::make_shared<StringNode>();
    string_node->line = cur_line_;
    string_node->value = std::get<std::string>(cur_token_.value.data);
    eat(STRING);
    node_ptr callee = std::move(string_node);
    while (cur_token_.type == LSQBRACKET) {
        eat(LSQBRACKET);
        if (cur_token_.type == COLON) {
            auto slice_node = std::make_shared<SliceNode>();
            slice_node->callee = std::move(callee);
            slice_node->line = cur_line_;
            slice_node->first = empty();
            eat(COLON);
            if (cur_token_.type == RSQBRACKET) {
                slice_node->last = empty();
            } else {
                slice_node->last = expr();
            }
            eat(RSQBRACKET);
            callee = std::move(slice_node);
        } else {
            auto expression = expr();
            if (cur_token_.type == COLON) {
                auto slice_node = std::make_shared<SliceNode>();
                slice_node->callee = std::move(callee);
                slice_node->line = cur_line_;
                slice_node->first = std::move(expression);
                eat(COLON);
                if (cur_token_.type == RSQBRACKET) {
                    slice_node->last = empty();
                } else {
                    slice_node->last = expr();
                }
                eat(RSQBRACKET);
                callee = std::move(slice_node);
            } else {
                auto item_node = std::make_shared<RValueItemNode>();
                item_node->line = cur_line_;
                item_node->callee = std::move(callee);
                item_node->index = std::move(expression);
                eat(RSQBRACKET);
                callee = std::move(item_node);
            }
        }
    }
    return callee;
}

std::vector<node_ptr> Parser::arg_list() {
    eat(LPAREN);
    while (cur_token_.type == LINE_BREAK) {
        cur_line_++;
        eat(LINE_BREAK);
    }
    std::vector<node_ptr> args;
    if (cur_token_.type == RPAREN) {
        eat(RPAREN);
        return args;
    }
    args.push_back(expr());
    while (cur_token_.type == LINE_BREAK) {
        cur_line_++;
        eat(LINE_BREAK);
    }
    while (cur_token_.type == COMMA) {
        eat(COMMA);
        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
        args.push_back(expr());
        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
    }
    eat(RPAREN);
    return args;
}

std::vector<VarNode> Parser::var_list() {
    eat(LPAREN);
    while (cur_token_.type == LINE_BREAK) {
        cur_line_++;
        eat(LINE_BREAK);
    }
    std::vector<VarNode> vars;
    if (cur_token_.type == RPAREN) {
        eat(RPAREN);
        return vars;
    }
    if (cur_token_.type != ID) {
        error("Expected identifier, but got " + token_type_to_str(cur_token_.type));
    }
    std::string name = std::get<std::string>(cur_token_.value.data);
    eat(ID);
    VarNode var;
    var.name = name;
    vars.push_back(std::move(var));
    while (cur_token_.type == LINE_BREAK) {
        cur_line_++;
        eat(LINE_BREAK);
    }
    while (cur_token_.type == COMMA) {
        eat(COMMA);
        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
        if (cur_token_.type != ID) {
            error("Expected identifier, but got " + token_type_to_str(cur_token_.type));
        }
        name = std::get<std::string>(cur_token_.value.data);
        eat(ID);
        VarNode var;
        var.name = name;
        vars.push_back(std::move(var));
        while (cur_token_.type == LINE_BREAK) {
            cur_line_++;
            eat(LINE_BREAK);
        }
    }
    eat(RPAREN);
    return vars;
}

node_ptr Parser::for_cycle_statement() {
    eat(FOR);
    if (cur_token_.type != ID) {
        error("Expected identifier, but got " + token_type_to_str(cur_token_.type));
    }
    std::string id = std::get<std::string>(cur_token_.value.data);
    eat(ID);
    eat(IN);
    auto seq = expr();
    auto body = for_statement_list();
    eat(END_FOR);
    
    auto for_node = std::make_shared<ForCycleNode>();
    for_node->line = cur_line_;
    for_node->sequence = std::move(seq);
    for_node->body = std::move(body);
    auto var_ptr = std::make_shared<VarNode>(id);
    var_ptr->line = cur_line_;
    for_node->var = std::move(var_ptr);
    return for_node;
}

node_ptr Parser::while_cycle_statement() {
    eat(WHILE);
    auto condition = expr();
    auto body = while_statement_list();
    eat(END_WHILE);
    auto while_node = std::make_shared<WhileCycleNode>();
    while_node->line = cur_line_;
    while_node->condition = std::move(condition);
    while_node->body = std::move(body);
    return while_node;
}

node_ptr Parser::condition_statement() {
    eat(IF);
    auto if_node = std::make_shared<IfNode>();
    if_node->line = cur_line_;
    if_node->condition = expr();
    eat(THEN);
    if_node->then_branch = if_statement_list();
    while (cur_token_.type == ELSE_IF) {
        eat(ELSE_IF);
        auto cond = expr();
        eat(THEN);
        auto stats = if_statement_list();
        auto pair = std::make_pair(std::move(cond), std::move(stats));
        if_node->else_if_branches.push_back(std::move(pair));
    }
    if (cur_token_.type == ELSE) {
        eat(ELSE);
        if_node->else_branch = else_statement_list();
    }
    eat(END_IF);
    return if_node;
}

node_ptr Parser::break_statement() {
    eat(BREAK);
    auto result = std::make_shared<BreakNode>();
    result->line = cur_line_;
    return result;
}

node_ptr Parser::continue_statement() {
    eat(CONTINUE);
    auto result = std::make_shared<ContinueNode>();
    result->line = cur_line_;
    return result;
}

node_ptr Parser::return_statement() {
    eat(RETURN);
    auto ret_node = std::make_shared<ReturnNode>();
    ret_node->line = cur_line_;
    if ((cur_token_.type == LINE_BREAK) || (cur_token_.type == END_FUNCTION)) {
        auto nil = std::make_shared<NilNode>();
        nil->line = cur_line_;
        return nil;
    }
    ret_node->return_expr = expr();
    return ret_node;
}