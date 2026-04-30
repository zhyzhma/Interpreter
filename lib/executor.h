#pragma once

#include <cmath>
#include <set>
#include <algorithm>
#include <iostream>
#include <type_traits>
#include "parser.h"

struct Value;
struct FuncType;

using Array = std::vector<std::pair<TypeName, Value>>;

using ReturnValueType = std::variant<std::monostate,
                                     double,
                                     std::shared_ptr<std::string>,
                                     std::shared_ptr<FuncType>,
                                     std::shared_ptr<Array>>;

using ValueType = std::variant<std::monostate,
                               double,
                               std::string,
                               std::pair<std::vector<double>, std::string>,
                               std::shared_ptr<std::string>,
                               std::shared_ptr<FuncType>,
                               std::shared_ptr<Array>,
                               std::pair<TypeName, ReturnValueType>>;

static const std::set<std::string> std_funcs = {"abs", "ceil", "floor", "round",
                                                "sqrt", "rnd", "parse_num", "to_string",
                                                "len", "lower", "upper", "split",
                                                "join", "replace", "range", "push",
                                                "pop", "insert", "remove", "sort",
                                                "print", "println", "read", "stacktrace"};

struct Value {
    ValueType data;

    Value() = default;
    Value(const Value& other) = default;
    Value(Value&& other) noexcept = default;
    Value& operator=(const Value& other) = default;
    Value& operator=(Value&& other) noexcept = default;

    bool operator==(const Value& other) const {
        return data == other.data;
    }

    template <typename T, typename = std::enable_if_t<
        !std::is_same_v<std::decay_t<T>, Value>>>
    explicit Value(T&& value) 
    : data(std::forward<T>(value))
    {}
};

class Environment {
private:
    std::unordered_map<std::string, std::pair<TypeName, Value>> variables_;
    std::shared_ptr<Environment> parent_;
    std::string function_name_;
public:
    Environment(const std::string& name, std::shared_ptr<Environment> parent = nullptr)
        : parent_(parent)
        , function_name_(name)
        {}
    
    std::shared_ptr<Environment> get_parent() const {
        return parent_;
    }

    std::string get_name() const {
        return function_name_;
    }

    std::pair<TypeName, Value> get(const std::string& name) const;
    std::pair<TypeName, Value> get_item(const std::string& name, const std::vector<double>& index);
    void assign(const std::string& name, TypeName type, Value value);
    void initialize(const std::string& name, TypeName type, Value value);
    void assign_item(const std::string& name, TypeName type, Value value, const std::vector<double>& indexes);
};

struct FuncType {
    std::vector<std::string> params;
    std::vector<std::shared_ptr<ASTNode>> body;
    std::shared_ptr<Environment> parent_env;
};

class Executor {
private:
    std::shared_ptr<Environment> global_env_;
    Parser parser_;
    std::ostream& output_;
    size_t func_counter_ = 0;
    size_t cur_line_ = 0;

    bool is_std_func(const std::string& name) {
        return std_funcs.find(name) != std_funcs.end();
    }

    size_t get_slice_boundary(double a, size_t size);
    bool to_bool(const std::pair<TypeName, Value>& condition);

    std::pair<TypeName, ReturnValueType> value_to_return_value(std::pair<TypeName, Value>&& value);
    std::pair<TypeName, Value> return_value_to_value(std::pair<TypeName, ReturnValueType>&& value);

    std::pair<TypeName, Value> execute_std_func(const std::string& name, 
                                                std::vector<std::pair<TypeName, Value>>& args, 
                                                const std::shared_ptr<Environment>& env);

    std::pair<TypeName, Value> abs(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> ceil(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> floor(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> round(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> sqrt(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> rnd(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> parse_num(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> to_string(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> len(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> lower(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> upper(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> split(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> join(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> replace(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> range(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> push(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> pop(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> insert(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> remove(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> sort(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> print(const std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> print(const std::pair<TypeName, Value>& obj);
    std::pair<TypeName, Value> println(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> read(std::vector<std::pair<TypeName, Value>>& args);
    std::pair<TypeName, Value> stacktrace(std::vector<std::pair<TypeName, Value>>& args, 
                                          const std::shared_ptr<Environment>& env);


    std::pair<TypeName, Value> get_value(const std::pair<TypeName, Value>& value, 
                                         std::shared_ptr<Environment>& env);
    std::string repeat_str_n_times(const std::string& str, double n);
    Array repeat_arr_n_times(const Array& arr, double n);
    void assign_value(TypeName var_or_item, std::shared_ptr<Environment>& env, const std::string& name, 
                      TypeName type, Value value, const std::vector<double>& indexes);


    bool handle_equal(TypeName real_left_type, const Value& real_left_value,
                        TypeName real_right_type, const Value& real_right_value);
    bool handle_less(TypeName real_left_type, const Value& real_left_value,
                       TypeName real_right_type, const Value& real_right_value);
    bool handle_loe(TypeName real_left_type, const Value& real_left_value,
                      TypeName real_right_type, const Value& real_right_value);

public:
    Executor(const std::istream& in, std::ostream& out)
    : parser_([&]{
            std::ostringstream tmp;
            tmp << in.rdbuf();
            return tmp.str();
        }() )
    , output_(out)
    {
        global_env_ = std::make_shared<Environment>("main");
    }

    void execute() {
        auto root = parser_.parse();
        visit_node(std::move(root), global_env_);
    }

    std::pair<TypeName, Value> handle_assign(const std::pair<TypeName, Value>& left,
                                                 const std::pair<TypeName, Value>& right,
                                                 TokenType op, std::shared_ptr<Environment>& env);

    std::pair<TypeName, Value> handle_bin_op(const std::pair<TypeName, Value>& left,
                                                 const std::pair<TypeName, Value>& right,
                                                 TokenType op, std::shared_ptr<Environment>& env);

    std::pair<TypeName, Value> visit_node(const node_ptr& node, std::shared_ptr<Environment>& env);

    void error(const std::string& err = "Runtime error") {
        throw std::runtime_error("Line " + std::to_string(cur_line_) + ": " + err);
    }
};