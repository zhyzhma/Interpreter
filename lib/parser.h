#pragma once

#include "lexer.h"

enum TypeName {
    NUMBER_TYPE, STRING_TYPE, ARRAY_TYPE, FUNCTION_TYPE, VAR_TYPE, L_ITEM_TYPE, R_ITEM_TYPE, 
    NIL_TYPE, BREAK_TYPE, CONTINUE_TYPE, RETURN_TYPE, EMPTY_TYPE
};

struct ASTNode {
    size_t line;
    virtual ~ASTNode() = default;
};

using node_ptr = std::shared_ptr<ASTNode>;

struct BinOpNode : ASTNode {
    TokenType op;
    node_ptr left;
    node_ptr right;
};

struct ProgramNode : ASTNode {
    std::vector<node_ptr> children;
};

struct VarNode : ASTNode {
    std::string name;

    VarNode() = default;

    VarNode(const std::string& n) 
    : name(n) 
    {}
};

struct LValueItemNode : ASTNode {
    std::string name;
    std::vector<node_ptr> index_vector;
};

struct RValueItemNode : ASTNode {
    node_ptr callee;
    node_ptr index;
};

struct NumNode : ASTNode {
    double value;
};

struct StringNode : ASTNode {
    std::string value;
};

struct ArrayNode : ASTNode {
    std::vector<node_ptr> value;
};

struct FuncNode : ASTNode {
    std::vector<VarNode> parameters;
    std::vector<node_ptr> body;
};

struct ForCycleNode : ASTNode {
    std::shared_ptr<VarNode> var;
    node_ptr sequence;
    std::vector<node_ptr> body;
};

struct WhileCycleNode : ASTNode {
    node_ptr condition;
    std::vector<node_ptr> body;
};

struct IfNode : public ASTNode {
    node_ptr condition;
    std::vector<node_ptr> then_branch;
    std::vector<std::pair<node_ptr, 
                std::vector<node_ptr>>> else_if_branches;
    std::vector<node_ptr> else_branch;
};

struct BreakNode : public ASTNode {};
struct ContinueNode : public ASTNode {};

struct ReturnNode : public ASTNode {
    node_ptr return_expr;
};

struct UnaryNode : public ASTNode {
    TokenType op;
    node_ptr operand;
};

struct CallNode : public ASTNode {
    node_ptr callee;
    std::vector<node_ptr> arguments;
};

struct SliceNode : public ASTNode {
    node_ptr callee;
    node_ptr first;
    node_ptr last;
};

struct NoOp : ASTNode {};

struct NilNode : ASTNode {};

bool is_assign_oper(TokenType type);

bool is_comp_oper(TokenType type);

class Parser {
private:
    Lexer lexer_;
    Token cur_token_;
    size_t cur_line_ = 1;
public:
    Parser(const std::string& programm)
    : lexer_(programm)
    , cur_token_(Token(NIL, std::monostate{}))
    {}

    Parser(std::string&& programm)
    : lexer_(std::move(programm))
    , cur_token_(Token(NIL, std::monostate{}))
    {}

    void error(const std::string& err = "Parsing error") {
        throw std::runtime_error("Line " + std::to_string(cur_line_) + ": " + err);
    }

    void eat(TokenType type);
    node_ptr empty();
    node_ptr parse();
    std::vector<node_ptr> parse_statements_until(TokenType type);
    std::vector<node_ptr> statement_list();
    std::vector<node_ptr> func_statement_list();
    std::vector<node_ptr> if_statement_list();
    std::vector<node_ptr> else_statement_list();
    std::vector<node_ptr> for_statement_list();
    std::vector<node_ptr> while_statement_list();
    node_ptr statement();
    node_ptr expr();
    node_ptr function();
    node_ptr assign_expr();
    node_ptr or_component();
    node_ptr and_component();
    node_ptr not_component();
    node_ptr comparison();
    node_ptr sum();
    node_ptr term();
    node_ptr factor();
    node_ptr power();
    node_ptr basic();
    node_ptr callable();
    node_ptr variable_or_slice_or_func_call();
    node_ptr basic_array();
    node_ptr array_or_element();
    node_ptr string();
    std::vector<node_ptr> arg_list();
    std::vector<VarNode> var_list();
    node_ptr for_cycle_statement();
    node_ptr while_cycle_statement();
    node_ptr condition_statement();
    node_ptr break_statement();
    node_ptr continue_statement();
    node_ptr return_statement();

    node_ptr handle_lvalue_brackets(const std::string& name);
    node_ptr handle_rvalue_brackets(node_ptr&& node);
};