#include "executor.h"

std::string type_name_to_str(TypeName type) {
    switch (type) {
        case STRING_TYPE:
            return "String";
        case NUMBER_TYPE:
            return "Number";
        case ARRAY_TYPE:
            return "Array";
        case FUNCTION_TYPE:
            return "Function";
        case VAR_TYPE:
            return "Variable";
        case L_ITEM_TYPE:
            return "Lvalue Item";
        case R_ITEM_TYPE:
            return "Rvalue Item";
        case NIL_TYPE:
            return "Nil";
        case BREAK_TYPE:
            return "Break";
        case CONTINUE_TYPE:
            return "Continue";
        case RETURN_TYPE:
            return "Return";
        case EMPTY_TYPE:
            return "Empty";
        default:
            return "Undefinded type";
    }
}

std::string double_to_string(double value) {
    char buf[32];
    auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), value);
    if (ec == std::errc()) {
        return std::string(buf, ptr);
    }
    return {};
}

size_t get_index(double a, size_t size) {
    double rounded = std::round(a);
    if (rounded != a) {
        throw std::runtime_error("Index must be an integer");
    }
    if (a >= 0) {
        size_t index = static_cast<size_t>(a);
        if (index >= size) {
            throw std::runtime_error("Index out of range");
        }
        return index;
    }
    double pos_index = static_cast<double>(size) + a;
    if (pos_index < 0) {
        throw std::runtime_error("Index out of range");
    }
    return static_cast<size_t>(pos_index);
}

size_t Executor::get_slice_boundary(double a, size_t size) {
    double rounded = std::round(a);
    if (rounded != a) {
        error("Slice boundary must be an integer");
    }
    if (a >= 0) {
        size_t index = static_cast<size_t>(a);
        if (index >= size) {
            return size;
        }
        return index;
    } 
    double pos_index = static_cast<double>(size) + a;
    if (pos_index < 0) {
        return 0;
    }
    return static_cast<size_t>(pos_index);
}

bool Executor::to_bool(const std::pair<TypeName, Value>& condition) {
    if (condition.first == NUMBER_TYPE) {
        double a = std::get<double>(condition.second.data);
        return static_cast<bool>(a);
    } else if (condition.first == STRING_TYPE) {
        auto& str_ptr = std::get<std::shared_ptr<std::string>>(condition.second.data);
        std::string& str = *str_ptr.get();
        return static_cast<bool>(str.size());
    } else if (condition.first == ARRAY_TYPE) {
        auto& arr_ptr = std::get<std::shared_ptr<Array>>(condition.second.data);
        Array& arr = *arr_ptr.get();
        return static_cast<bool>(arr.size());
    } else if (condition.first == NIL_TYPE) {
        return false;
    } else {
        error(type_name_to_str(condition.first) + " can't be a condition");
    }
    return false;
}

using ReturnPair = std::pair<TypeName, ReturnValueType>;

ReturnPair Executor::value_to_return_value(std::pair<TypeName, Value>&& value) {
    if (value.first == NUMBER_TYPE) {
        double number = std::get<double>(value.second.data);
        return std::make_pair(NUMBER_TYPE, ReturnValueType(number));
    } else if (value.first == STRING_TYPE) {
        auto& string_ptr = std::get<std::shared_ptr<std::string>>(value.second.data);
        return std::make_pair(STRING_TYPE, ReturnValueType(std::move(string_ptr)));
    } else if (value.first == ARRAY_TYPE) {
        auto& array_ptr = std::get<std::shared_ptr<Array>>(value.second.data);
        return std::make_pair(ARRAY_TYPE, ReturnValueType(std::move(array_ptr)));
    } else if (value.first == FUNCTION_TYPE) {
        auto& func_ptr = std::get<std::shared_ptr<FuncType>>(value.second.data);
        return std::make_pair(FUNCTION_TYPE, ReturnValueType(std::move(func_ptr)));
    } else if (value.first == NIL_TYPE) {
        return std::make_pair(NIL_TYPE, std::monostate{});
    } else {
        throw std::runtime_error(type_name_to_str(value.first) + " can't be returned");
    }
}

std::pair<TypeName, Value> Executor::return_value_to_value(ReturnPair&& value) {
    if (value.first == NUMBER_TYPE) {
        double number = std::get<double>(value.second);
        return std::make_pair(NUMBER_TYPE, Value(number));
    } else if (value.first == STRING_TYPE) {
        auto& string_ptr = std::get<std::shared_ptr<std::string>>(value.second);
        return std::make_pair(STRING_TYPE, Value(std::move(string_ptr)));
    } else if (value.first == ARRAY_TYPE) {
        auto& array_ptr = std::get<std::shared_ptr<Array>>(value.second);
        return std::make_pair(ARRAY_TYPE, Value(std::move(array_ptr)));
    } else if (value.first == FUNCTION_TYPE) {
        auto& func_ptr = std::get<std::shared_ptr<FuncType>>(value.second);
        return std::make_pair(FUNCTION_TYPE, Value(std::move(func_ptr)));
    } else if (value.first == NIL_TYPE) {
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } else {
        throw std::runtime_error(type_name_to_str(value.first) + " can't be returned");
    }
}

std::pair<TypeName, Value> Environment::get(const std::string& name) const {
    if (variables_.find(name) != variables_.end()) {
        return variables_.at(name);
    }
    if (parent_) {
        return parent_->get(name);
    }
    throw std::runtime_error("Variable " + name + " is undefined");
}

std::pair<TypeName, Value> Environment::get_item(const std::string& name, const std::vector<double>& indexes) {
    if (variables_.find(name) != variables_.end()) {
        auto& pair = variables_[name];
        if ((pair.first != ARRAY_TYPE) && (pair.first != STRING_TYPE)) {
            throw std::runtime_error("Item access is supported only for arrays and strings");
        }
        if (indexes.size() == 0) {
            throw std::runtime_error("Can't access item without indexes");
        }
        if (pair.first == ARRAY_TYPE) {
            auto& ptr = std::get<std::shared_ptr<Array>>(pair.second.data);
            Array& array = *ptr.get();
            size_t pos_index;
            pos_index = get_index(indexes[0], array.size());
            auto* elem = &array[pos_index];
            for (size_t i = 1; i < indexes.size(); ++i) {
                if (elem->first == ARRAY_TYPE) {
                    auto& elem_ptr = std::get<std::shared_ptr<Array>>(elem->second.data);
                    Array& elem_array = *elem_ptr.get();
                    pos_index = get_index(indexes[i], elem_array.size());
                    elem = &elem_array[pos_index];
                } else if (elem->first == STRING_TYPE) {
                    auto& elem_ptr = std::get<std::shared_ptr<std::string>>(pair.second.data);
                    std::string& elem_string = *elem_ptr.get();
                    pos_index = get_index(indexes[i], elem_string.size());
                    std::string new_string = std::string(1, elem_string[pos_index]);
                    auto str_ptr = std::make_shared<std::string>(std::move(new_string));
                    *elem = std::make_pair(STRING_TYPE, Value(std::move(str_ptr)));
                } else {
                    throw std::runtime_error("Item access is supported only for arrays and strings");
                }
            }
            return *elem;
        } else if (pair.first == STRING_TYPE) {
            auto& ptr = std::get<std::shared_ptr<std::string>>(pair.second.data);
            std::string& string = *ptr.get();
            size_t pos_index;
            pos_index = get_index(indexes[0], string.size());
            auto elem = std::string(1, string[pos_index]);
            for (size_t i = 1; i < indexes.size(); ++i) {
                pos_index = get_index(indexes[i], elem.size());
                elem = std::string(1, elem[pos_index]);
            }
            auto str_ptr = std::make_shared<std::string>(std::move(elem));
            return std::make_pair(STRING_TYPE, Value(std::move(str_ptr)));
        }
    }
    if (parent_) {
        return parent_->get_item(name, indexes);
    }
    throw std::runtime_error("Variable " + name + " is undefined");
}

void Environment::assign(const std::string& name, TypeName type, Value value) {
    if (variables_.find(name) != variables_.end()) {
        variables_[name] = std::make_pair(type, value);
        return;
    }
    if (parent_) {
        parent_->assign(name, type, value);
        return;
    }
    variables_[name] = std::make_pair(type, value);
}

void Environment::initialize(const std::string& name, TypeName type, Value value) {
    variables_[name] = std::make_pair(type, value);
}

void Environment::assign_item(const std::string& name, TypeName type, Value value, const std::vector<double>& indexes) {
    if (variables_.find(name) != variables_.end()) {
        auto& pair = variables_[name];
        if (pair.first != ARRAY_TYPE) {
            throw std::runtime_error("Item assigment is supported only for arrays");
        }
        if (indexes.size() == 0) {
            throw std::runtime_error("Can't access item without indexes");
        }
        auto& ptr = std::get<std::shared_ptr<Array>>(pair.second.data);
        Array& array = *ptr.get();
        
        size_t pos_index;
        pos_index = get_index(indexes[0], array.size());
        auto* elem = &array[pos_index];
        for (size_t i = 1; i < indexes.size(); ++i) {
            if (elem->first == ARRAY_TYPE) {
                auto& elem_ptr = std::get<std::shared_ptr<Array>>(elem->second.data);
                Array& elem_array = *elem_ptr.get();
                pos_index = get_index(indexes[i], elem_array.size());
                elem = &elem_array[pos_index];
            } else {
                throw std::runtime_error("Item assigment is supported only for arrays");
            }
        }
        *elem = std::make_pair(type, value);
        return;
    }
    if (parent_) {
        parent_->assign_item(name, type, value, indexes);
        return;
    }
    throw std::runtime_error("Variable " + name + " is undefined");
}

std::pair<TypeName, Value> Executor::execute_std_func(const std::string& name, 
                                            std::vector<std::pair<TypeName, Value>>& args, 
                                            const std::shared_ptr<Environment>& env) {
    if (name == "abs") {
        return abs(args);
    } else if (name == "ceil") {
        return ceil(args);
    } else if (name == "floor") {
        return floor(args);
    } else if (name == "round") {
        return round(args);
    } else if (name == "sqrt") {
        return sqrt(args);
    } else if (name == "rnd") {
        return rnd(args);
    } else if (name == "parse_num") {
        return parse_num(args);
    } else if (name == "to_string") {
        return to_string(args);
    } else if (name == "len") {
        return len(args);
    } else if (name == "lower") {
        return lower(args);
    } else if (name == "upper") {
        return upper(args);
    } else if (name == "split") {
        return split(args);
    } else if (name == "join") {
        return join(args);
    } else if (name == "replace") {
        return replace(args);
    } else if (name == "range") {
        return range(args);
    } else if (name == "push") {
        return push(args);
    } else if (name == "pop") {
        return pop(args);
    } else if (name == "insert") {
        return insert(args);
    } else if (name == "remove") {
        return remove(args);
    } else if (name == "sort") {
        return sort(args);
    } else if (name == "print") {
        return print(args);
    } else if (name == "println") {
        return println(args);
    } else if (name == "read") {
        return read(args);
    } else if (name == "stacktrace") {
        return stacktrace(args, env);
    } 
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::abs(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'abs': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'abs' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    return std::make_pair(NUMBER_TYPE, Value(std::abs(num)));
}

std::pair<TypeName, Value> Executor::ceil(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'ceil': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'ceil' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    return std::make_pair(NUMBER_TYPE, Value(std::ceil(num)));
}

std::pair<TypeName, Value> Executor::floor(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'floor': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'floor' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    return std::make_pair(NUMBER_TYPE, Value(std::floor(num)));
}

std::pair<TypeName, Value> Executor::round(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'round': expected 1, but "
                + std::to_string(args.size()) + " given");
    }  
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'round' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    return std::make_pair(NUMBER_TYPE, Value(std::round(num)));
}

std::pair<TypeName, Value> Executor::sqrt(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'sqrt': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'sqrt' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    return std::make_pair(NUMBER_TYPE, Value(std::sqrt(num)));
}

std::pair<TypeName, Value> Executor::rnd(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'rnd': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'rnd' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    double rounded = std::round(num);
    if (rounded != num) {
        error("Argument of function 'rnd' must be an integer");
    }
    if (rounded < 1) {
        error("Argument of function 'rnd' must be positive");
    }
    int n = static_cast<int>(rounded);
    std::srand(std::time(nullptr));
    int random_number = std::rand() % n;
    return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(random_number)));
}

std::pair<TypeName, Value> Executor::parse_num(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'parse_num': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != STRING_TYPE) {
        error("Can't call function 'parse_num' from " + type_name_to_str(pair.first));
    }
    auto& str_ptr = std::get<std::shared_ptr<std::string>>(pair.second.data);
    std::string& str = *str_ptr.get();
    double num;
    try {
        num = std::stod(str);
    } catch (const std::invalid_argument& ex) {
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } catch (const std::out_of_range& ex) {
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    }
    return std::make_pair(NUMBER_TYPE, Value(num));
}

std::pair<TypeName, Value> Executor::to_string(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'to_string': expected 1, but "
                + std::to_string(args.size()) + " given");
    }  
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != NUMBER_TYPE) {
        error("Can't call function 'to_string' from " + type_name_to_str(pair.first));
    }
    double num = std::get<double>(pair.second.data);
    return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>(double_to_string(num))));
}

std::pair<TypeName, Value> Executor::len(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'len': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first == STRING_TYPE) {
        auto& str_ptr = std::get<std::shared_ptr<std::string>>(pair.second.data);
        std::string& str = *str_ptr.get();
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(str.size())));
    } else if (pair.first == ARRAY_TYPE) {
        auto& arr_ptr = std::get<std::shared_ptr<Array>>(pair.second.data);
        Array& arr = *arr_ptr.get();
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(arr.size())));
    } else {
        error("Can't call function 'len' from " + type_name_to_str(pair.first));
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::lower(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'lower': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != STRING_TYPE) {
        error("Can't call function 'lower' from " + type_name_to_str(pair.first));
    }
    auto& str_ptr = std::get<std::shared_ptr<std::string>>(pair.second.data);
    std::string& str = *str_ptr.get();
    std::string copy = str;
    std::transform(copy.begin(), copy.end(), copy.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>(std::move(copy))));
}

std::pair<TypeName, Value> Executor::upper(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'upper': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& pair = args[0];
    if (pair.first != STRING_TYPE) {
        error("Can't call function 'lower' from " + type_name_to_str(pair.first));
    }
    auto& str_ptr = std::get<std::shared_ptr<std::string>>(pair.second.data);
    std::string& str = *str_ptr.get();
    std::string copy = str;
    std::transform(copy.begin(), copy.end(), copy.begin(), [](unsigned char c) {
        return std::toupper(c);
    });
    return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>(std::move(copy))));
}

std::pair<TypeName, Value> Executor::split(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 2) {
        error("Incorrect number of arguments to call function 'split': expected 2, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& str_pair = args[0];
    std::pair<TypeName, Value>& delim_pair = args[1];
    if (str_pair.first != STRING_TYPE) {
        error("The first argument of function 'split' must be string, but " 
                + type_name_to_str(str_pair.first) + " given");
    }
    if (delim_pair.first != STRING_TYPE) {
        error("The second argument of function 'split' must be string, but " 
                + type_name_to_str(delim_pair.first) + " given");
    }
    Array splited;
    auto& str_ptr = std::get<std::shared_ptr<std::string>>(str_pair.second.data);
    std::string& str = *str_ptr.get();
    auto& delim_ptr = std::get<std::shared_ptr<std::string>>(delim_pair.second.data);
    std::string& delim = *delim_ptr.get();
    size_t begin = 0;
    size_t end = str.find(delim);
    while (end != std::string::npos) {
        auto substr_ptr = std::make_shared<std::string>(str.substr(begin, end - begin));
        splited.push_back(std::make_pair(STRING_TYPE, Value(std::move(substr_ptr))));
        begin = end + delim.size();
        end = str.find(delim, begin);
    }
    auto substr_ptr = std::make_shared<std::string>(str.substr(begin));
    splited.push_back(std::make_pair(STRING_TYPE, Value(std::move(substr_ptr))));
    return std::make_pair(ARRAY_TYPE, Value(std::make_shared<Array>(std::move(splited))));
}

std::pair<TypeName, Value> Executor::join(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 2) {
        error("Incorrect number of arguments to call function 'join': expected 2, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& arr_pair = args[0];
    std::pair<TypeName, Value>& delim_pair = args[1];
    if (arr_pair.first != ARRAY_TYPE) {
        error("The first argument of function 'join' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    if (delim_pair.first != STRING_TYPE) {
        error("The second argument of function 'join' must be string, but " 
                + type_name_to_str(delim_pair.first) + " given");
    }
    std::string joined;
    auto& arr_ptr = std::get<std::shared_ptr<Array>>(arr_pair.second.data);
    Array& arr = *arr_ptr.get();
    auto& delim_ptr = std::get<std::shared_ptr<std::string>>(delim_pair.second.data);
    std::string& delim = *delim_ptr.get();
    if (!arr.size()) {
        return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>("")));
    }
    if (arr[0].first != STRING_TYPE) {
        error("In function 'join' all the elements of the sequence must be strings, but found "
                + type_name_to_str(arr[0].first) + " at the 0 index");
    }
    auto& str_ptr = std::get<std::shared_ptr<std::string>>(arr[0].second.data);
    std::string& str = *str_ptr.get();
    joined += str;
    for (size_t i = 1; i < arr.size(); ++i) {
        joined += delim;
        if (arr[i].first != STRING_TYPE) {
            error("In function 'join' all the elements of the sequence must be strings, but found "
                + type_name_to_str(arr[i].first) + " at the" + std::to_string(i) + " index");
        }
        auto& str_ptr = std::get<std::shared_ptr<std::string>>(arr[i].second.data);
        std::string& str = *str_ptr.get();
        joined += str;
    }
    return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>(std::move(joined))));
}

std::pair<TypeName, Value> Executor::replace(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 3) {
        error("Incorrect number of arguments to call function 'replace': expected 3, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& str_pair = args[0];
    std::pair<TypeName, Value>& old_pair = args[1];
    std::pair<TypeName, Value>& new_pair = args[2];
    if (str_pair.first != STRING_TYPE) {
        error("The first argument of function 'replace' must be array, but " 
                + type_name_to_str(str_pair.first) + " given");
    }
    if (old_pair.first != STRING_TYPE) {
        error("The second argument of function 'replace' must be string, but " 
                + type_name_to_str(old_pair.first) + " given");
    }
    if (new_pair.first != STRING_TYPE) {
        error("The third argument of function 'replace' must be string, but " 
                + type_name_to_str(new_pair.first) + " given");
    }
    std::string joined;
    auto& str_ptr = std::get<std::shared_ptr<std::string>>(str_pair.second.data);
    std::string& str = *str_ptr.get();
    auto& old_ptr = std::get<std::shared_ptr<std::string>>(old_pair.second.data);
    std::string& old_str = *old_ptr.get();
    auto& new_ptr = std::get<std::shared_ptr<std::string>>(new_pair.second.data);
    std::string& new_str = *new_ptr.get();
    size_t begin = 0;
    size_t end = str.find(old_str);
    while (end != std::string::npos) {
        joined += str.substr(begin, end - begin);
        joined += new_str;
        begin = end + old_str.size();
        end = str.find(old_str, begin);
    }
    joined += str.substr(begin);
    return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>(std::move(joined))));
}

std::pair<TypeName, Value> Executor::range(std::vector<std::pair<TypeName, Value>>& args) {
    double x;
    double y;
    double step;
    if (args.size() == 3) {
        std::pair<TypeName, Value>& x_pair = args[0];
        std::pair<TypeName, Value>& y_pair = args[1];
        std::pair<TypeName, Value>& step_pair = args[2];
        if (x_pair.first != NUMBER_TYPE) {
                error("The first argument of function 'range' must be number, but " 
                    + type_name_to_str(x_pair.first) + " given");
        }
        if (y_pair.first != NUMBER_TYPE) {
                error("The second argument of function 'range' must be number, but " 
                    + type_name_to_str(x_pair.first) + " given");
        }
        if (step_pair.first != NUMBER_TYPE) {
                error("The third argument of function 'range' must be number, but " 
                    + type_name_to_str(x_pair.first) + " given");
        }
        x = std::get<double>(x_pair.second.data);
        y = std::get<double>(y_pair.second.data);
        step = std::get<double>(step_pair.second.data);
    } else if (args.size() == 2) {
        std::pair<TypeName, Value>& x_pair = args[0];
        std::pair<TypeName, Value>& y_pair = args[1];
        if (x_pair.first != NUMBER_TYPE) {
                error("The first argument of function 'range' must be number, but " 
                    + type_name_to_str(x_pair.first) + " given");
        }
        if (y_pair.first != NUMBER_TYPE) {
                error("The second argument of function 'range' must be number, but " 
                    + type_name_to_str(x_pair.first) + " given");
        }
        x = std::get<double>(x_pair.second.data);
        y = std::get<double>(y_pair.second.data);
        step = 1.0;
    } else if (args.size() == 1) {
        std::pair<TypeName, Value>& y_pair = args[0];
        if (y_pair.first != NUMBER_TYPE) {
                error("The first argument of function 'range' must be number, but " 
                    + type_name_to_str(y_pair.first) + " given");
        }
        x = 0.0;
        y = std::get<double>(y_pair.second.data);
        step = 1.0;
    } else {
        error("Incorrect number of arguments to call function 'range': "
                + std::to_string(args.size()));
    }
    
    Array arr;
    if (step > 0) {
        while (x < y) {
            arr.push_back(std::make_pair(NUMBER_TYPE, Value(x)));
            x += step;
        }
    } else if (step < 0) {
        while (x > y) {
            arr.push_back(std::make_pair(NUMBER_TYPE, Value(x)));
            x += step;
        }
    } else {
        error("Range step can't be equal to zero");
    }
    
    return std::make_pair(ARRAY_TYPE, Value(std::make_shared<Array>(std::move(arr))));
}

std::pair<TypeName, Value> Executor::push(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 2) {
        error("Incorrect number of arguments to call function 'push': expected 2, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& arr_pair = args[0];
    std::pair<TypeName, Value>& obj = args[1];
    if (arr_pair.first != ARRAY_TYPE) {
        error("The first argument of function 'push' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    auto& arr_ptr = std::get<std::shared_ptr<Array>>(arr_pair.second.data);
    Array& arr = *arr_ptr.get();
    arr.push_back(obj);
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::pop(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'pop': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& arr_pair = args[0];
    if (arr_pair.first != ARRAY_TYPE) {
        error("The first argument of function 'pop' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    auto& arr_ptr = std::get<std::shared_ptr<Array>>(arr_pair.second.data);
    Array& arr = *arr_ptr.get();
    if (arr.empty()) {
        error("Can't pop from empty list");
    }
    auto obj = arr.back();
    arr.pop_back();
    return obj;
}

std::pair<TypeName, Value> Executor::insert(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 3) {
        error("Incorrect number of arguments to call function 'insert': expected 3, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& arr_pair = args[0];
    std::pair<TypeName, Value>& index_pair = args[1];
    std::pair<TypeName, Value>& obj = args[2];
    if (arr_pair.first != ARRAY_TYPE) {
        error("The first argument of function 'insert' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    if (index_pair.first != NUMBER_TYPE) {
        error("The second argument of function 'insert' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    auto& arr_ptr = std::get<std::shared_ptr<Array>>(arr_pair.second.data);
    Array& arr = *arr_ptr.get();
    double index = std::get<double>(index_pair.second.data);
    double rounded = std::round(index);
    if (rounded != index) {
        error("Insert index must be an integer");
    }
    if (index > arr.size()) {
        arr.insert(arr.end(), obj);
    } else if (index < 0) {
        index += arr.size();
        if (index < 0) {
            arr.insert(arr.begin(), obj);
        } else {
            arr.insert(arr.begin() + index, obj);
        }
    } else {
        arr.insert(arr.begin() + index, obj);
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::remove(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 2) {
        error("Incorrect number of arguments to call function 'remove': expected 2, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& arr_pair = args[0];
    std::pair<TypeName, Value>& index_pair = args[1];
    if (arr_pair.first != ARRAY_TYPE) {
        error("The first argument of function 'insert' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    if (index_pair.first != NUMBER_TYPE) {
        error("The second argument of function 'insert' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    auto& arr_ptr = std::get<std::shared_ptr<Array>>(arr_pair.second.data);
    Array& arr = *arr_ptr.get();
    double index = std::get<double>(index_pair.second.data);
    try {
        double pos_index = get_index(index, arr.size());
        arr.erase(arr.begin() + pos_index);
    } catch (const std::runtime_error& ex) {
        error(ex.what());
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::sort(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'sort': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    std::pair<TypeName, Value>& arr_pair = args[0];
    if (arr_pair.first != ARRAY_TYPE) {
        error("The first argument of function 'sort' must be array, but " 
                + type_name_to_str(arr_pair.first) + " given");
    }
    auto& arr_ptr = std::get<std::shared_ptr<Array>>(arr_pair.second.data);
    Array& arr = *arr_ptr.get();
    bool strings = false;
    bool numbers = false;
    for (auto& item : arr) {
        if (item.first == NUMBER_TYPE) {
            numbers = true;
        } else if (item.first == STRING_TYPE) {
            strings = true;
        } else {
            error("In function 'sort': " + type_name_to_str(item.first) + 
                    " can't be compared with any type");
        }
    }
    if (strings && numbers) {
        error("In function 'sort': String and Number can't be compared");
    } else if (strings) {
        std::sort(arr.begin(), arr.end(), [](const std::pair<TypeName, Value>& a, 
                                                        const std::pair<TypeName, Value>& b) {
            auto& a_ptr = std::get<std::shared_ptr<std::string>>(a.second.data);
            std::string& a_str = *a_ptr.get();
            auto& b_ptr = std::get<std::shared_ptr<std::string>>(b.second.data);
            std::string& b_str = *b_ptr.get();
            return a_str < b_str;
        });
    } else if (numbers) {
        std::sort(arr.begin(), arr.end(), [](const std::pair<TypeName, Value>& a, 
                                                        const std::pair<TypeName, Value>& b) {
            double x = std::get<double>(a.second.data);
            double y = std::get<double>(b.second.data);
            return x < y;
        });
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::print(const std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 1) {
        error("Incorrect number of arguments to call function 'print': expected 1, but "
                + std::to_string(args.size()) + " given");
    } 
    const std::pair<TypeName, Value>& obj = args[0];
    if (obj.first == NIL_TYPE) {
        output_ << "nil";
    } else if (obj.first == NUMBER_TYPE) {
        double x = std::get<double>(obj.second.data);
        output_ << x;
    } else if (obj.first == STRING_TYPE) {
        auto& str_ptr = std::get<std::shared_ptr<std::string>>(obj.second.data);
        std::string& str = *str_ptr.get();
        output_ << str;
    } else if (obj.first == ARRAY_TYPE) {
        auto& arr_ptr = std::get<std::shared_ptr<Array>>(obj.second.data);
        Array& arr = *arr_ptr.get();
        output_ << "[";
        if (arr.size() == 0) {
            output_ << "]";
        } else {
            print(arr[0]);
            for (size_t i = 1; i < arr.size(); ++i) {
                output_ << ", ";
                print(arr[i]);
            }
            output_ << "]";
        }
    } else {
        error(type_name_to_str(obj.first) + " can't be printed");
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::print(const std::pair<TypeName, Value>& obj) {
    if (obj.first == NUMBER_TYPE) {
        double x = std::get<double>(obj.second.data);
        output_ << x;
    } else if (obj.first == STRING_TYPE) {
        auto& str_ptr = std::get<std::shared_ptr<std::string>>(obj.second.data);
        std::string& str = *str_ptr.get();
        output_ << str;
    } else if (obj.first == ARRAY_TYPE) {
        auto& arr_ptr = std::get<std::shared_ptr<Array>>(obj.second.data);
        Array& arr = *arr_ptr.get();
        output_ << "[";
        if (arr.size() == 0) {
            output_ << "]";
        } else {
            print(arr[0]);
            for (size_t i = 1; i < arr.size(); ++i) {
                output_ << ", ";
                print(arr[i]);
            }
            output_ << "]";
        }
    } else {
        error(type_name_to_str(obj.first) + "can't be printed");
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::println(std::vector<std::pair<TypeName, Value>>& args) {
    print(args);
    output_ << "\n";
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::read(std::vector<std::pair<TypeName, Value>>& args) {
    if (args.size() != 0) {
        error("Incorrect number of arguments to call function 'read': expected 0, but "
                + std::to_string(args.size()) + " given");
    }
    std::string line;
    std::getline(std::cin, line);
    return std::make_pair(STRING_TYPE, Value(std::make_shared<std::string>(line)));
}

std::pair<TypeName, Value> Executor::stacktrace(std::vector<std::pair<TypeName, Value>>& args, 
                                        const std::shared_ptr<Environment>& env) {
    if (args.size() != 0) {
        error("Incorrect number of arguments to call function 'stacktrace': expected 0, but "
                + std::to_string(args.size()) + " given");
    }
    Array stack;
    std::shared_ptr<Environment> parent_env = env->get_parent();
    auto ptr = std::make_shared<std::string>(env->get_name());
    stack.push_back(std::make_pair(STRING_TYPE, Value(std::move(ptr))));
    while (parent_env != nullptr) {
        auto ptr = std::make_shared<std::string>(parent_env->get_name());
        stack.push_back(std::make_pair(STRING_TYPE, Value(std::move(ptr))));
        parent_env = parent_env->get_parent();
    }
    return std::make_pair(ARRAY_TYPE, Value(std::make_shared<Array>(std::move(stack))));
}

std::pair<TypeName, Value> Executor::get_value(const std::pair<TypeName, Value>& value, 
                                        std::shared_ptr<Environment>& env) {
    if (value.first == VAR_TYPE) {
        std::pair<TypeName, Value> result;
        try {
            result = env->get(std::get<std::string>(value.second.data));
        } catch (const std::runtime_error& ex) {
            error(ex.what());
        }
        return result;
    } else if (value.first == L_ITEM_TYPE) {
        auto& pair = std::get<std::pair<std::vector<double>, std::string>>(value.second.data);
        auto& indexes = pair.first;
        const std::string& name = pair.second;
        std::pair<TypeName, Value> result;
        try {
            result = env->get_item(name, indexes);
        } catch (const std::runtime_error& ex) {
            error(ex.what());
        }
        return result;
    }
    return value;
}

std::string Executor::repeat_str_n_times(const std::string& str, double n) {
    std::string result = "";
    if (n <= 0) {
        return result;
    }
    long long int_part = static_cast<long long>(n);
    double frac_part = n - int_part;
    for (long long i = 0; i < int_part; ++i) {
        result += str;
    }
    result += str.substr(0, std::ceil(str.size() * frac_part));
    return result;
}

Array Executor::repeat_arr_n_times(const Array& arr, double n) {
    Array result;
    if (n <= 0) {
        return result;
    }
    long long int_part = static_cast<long long>(n);
    double frac_part = n - int_part;
    for (long long i = 0; i < int_part; ++i) {
        result.insert(result.end(), arr.begin(), arr.end());
    }
    result.insert(result.end(), arr.begin(), arr.begin() + std::ceil(arr.size() * frac_part));
    return result;
}

void Executor::assign_value(TypeName var_or_item, std::shared_ptr<Environment>& env, const std::string& name, 
                    TypeName type, Value value, const std::vector<double>& indexes) {
    if (var_or_item == VAR_TYPE) {
        env->assign(name, type, value);
    } else if (var_or_item == L_ITEM_TYPE) {
        try {
            env->assign_item(name, type, value, indexes);
        } catch (const std::runtime_error& ex) {
            error(ex.what());
        }
    }
}

bool Executor::handle_equal(TypeName real_left_type, const Value& real_left_value,
                    TypeName real_right_type, const Value& real_right_value) {
    if ((real_left_type == NIL_TYPE) && (real_right_type == NIL_TYPE)) {
        return true;
    } else if ((real_left_type == NIL_TYPE) || (real_right_type == NIL_TYPE)) {
        return false;
    } else if ((real_left_type == NUMBER_TYPE) && (real_right_type == NUMBER_TYPE)) {
        double a = std::get<double>(real_left_value.data);
        double b = std::get<double>(real_right_value.data);
        return a == b;
    } else if ((real_left_type == STRING_TYPE) && (real_right_type == STRING_TYPE)) {
        auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
        auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
        std::string& a_ref = *a.get();
        std::string& b_ref = *b.get();
        return a_ref == b_ref;
    } else if ((real_left_type == ARRAY_TYPE) && (real_right_type == ARRAY_TYPE)) {
        auto a = std::get<std::shared_ptr<Array>>(real_left_value.data);
        auto b = std::get<std::shared_ptr<Array>>(real_right_value.data);
        Array& a_ref = *a.get();
        Array& b_ref = *b.get();

        return a_ref == b_ref;
    } else {
        error("Can't compare " + type_name_to_str(real_left_type) + " and " 
                + type_name_to_str(real_right_type));
    }
    return false;
}

bool Executor::handle_less(TypeName real_left_type, const Value& real_left_value,
                    TypeName real_right_type, const Value& real_right_value) {
    if ((real_left_type == NUMBER_TYPE) && (real_right_type == NUMBER_TYPE)) {
        double a = std::get<double>(real_left_value.data);
        double b = std::get<double>(real_right_value.data);
        return a < b;
    } else if ((real_left_type == STRING_TYPE) && (real_right_type == STRING_TYPE)) {
        auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
        auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
        std::string& a_ref = *a.get();
        std::string& b_ref = *b.get();
        return a_ref < b_ref;
    } else {
        error("Can't compare " + type_name_to_str(real_left_type) + " and " 
                + type_name_to_str(real_right_type));
    }
    return false;
}

bool Executor::handle_loe(TypeName real_left_type, const Value& real_left_value,
                    TypeName real_right_type, const Value& real_right_value) {
    if ((real_left_type == NUMBER_TYPE) && (real_right_type == NUMBER_TYPE)) {
        double a = std::get<double>(real_left_value.data);
        double b = std::get<double>(real_right_value.data);
        return a <= b;
    } else if ((real_left_type == STRING_TYPE) && (real_right_type == STRING_TYPE)) {
        auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
        auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
        std::string& a_ref = *a.get();
        std::string& b_ref = *b.get();
        return a_ref <= b_ref;
    } else {
        error("Can't compare " + type_name_to_str(real_left_type) + " and " 
                + type_name_to_str(real_right_type));
    }
    return false;
}

std::pair<TypeName, Value> Executor::handle_assign(const std::pair<TypeName, Value>& left,
                                                const std::pair<TypeName, Value>& right,
                                                TokenType op, std::shared_ptr<Environment>& env) {
    TypeName left_type = left.first;
    Value left_value = left.second;
    TypeName right_type = right.first;
    Value right_value = right.second;

    if ((left_type != VAR_TYPE) && (left_type != L_ITEM_TYPE)) {
        error("Left part of assignment must be a variable or a lvalue item");
    }

    std::string* name_ptr = nullptr;
    std::vector<double> indexes;
    if (left_type == VAR_TYPE) {
        name_ptr = &std::get<std::string>(left_value.data);
    } else {
        auto& pair = std::get<std::pair<std::vector<double>, std::string>>(left_value.data);
        name_ptr = &pair.second;
        indexes = pair.first;
    }
    const std::string& name = *name_ptr;
    
    auto real_right = get_value(right, env);
    TypeName real_right_type = real_right.first;
    Value real_right_value = real_right.second;

    if (op == ASSIGN) {
        if (left_type == VAR_TYPE) {
            env->initialize(name, real_right_type, real_right_value);
            std::pair<TypeName, Value> result;
            try {
                result = env->get(name);
            } catch (const std::runtime_error& ex) {
                error(ex.what());
            }
            return result;
        }
        try {
            env->assign_item(name, real_right_type, real_right_value, indexes);
        } catch (const std::runtime_error& ex) {
            error(ex.what());
        }
        std::pair<TypeName, Value> result;
        try {
            result = env->get_item(name, indexes);
        } catch (const std::runtime_error& ex) {
            error(ex.what());
        }
        return result;
    } 

    auto real_left = get_value(left, env);
    TypeName real_left_type = real_left.first;
    Value real_left_value = real_left.second;

    if (op == PLUSASSIGN) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            assign_value(left_type, env, name, NUMBER_TYPE, Value(a + b), indexes);
        } else if (real_left_type == STRING_TYPE && real_right_type == STRING_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
            auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
            std::string& a_ref = *a.get();
            std::string& b_ref = *b.get();
            a_ref += b_ref;
        } else if (real_left_type == ARRAY_TYPE && real_right_type == ARRAY_TYPE) {
            auto a = std::get<std::shared_ptr<Array>>(real_left_value.data);
            auto b = std::get<std::shared_ptr<Array>>(real_right_value.data);
            Array& a_ref = *a.get();
            Array& b_ref = *b.get();
            a_ref.insert(a_ref.end(), b_ref.begin(), b_ref.end());
        } else {
            error("Can't add " + type_name_to_str(real_left_type) + " to " + type_name_to_str(real_right_type));
        }
    } else if (op == MINUSASSIGN) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            assign_value(left_type, env, name, NUMBER_TYPE, Value(a - b), indexes);
        } else if (real_left_type == STRING_TYPE && real_right_type == STRING_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
            auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
            std::string& a_ref = *a.get();
            std::string& b_ref = *b.get();
            if ((a_ref.size() >= b_ref.size())) {
                std::string suffix = a_ref.substr(a_ref.size() - b_ref.size());
                if (suffix == b_ref) {
                    a_ref = a_ref.substr(0, a_ref.size() - b_ref.size());
                }
            }
        } else {
            error("Can't substract " + type_name_to_str(real_right_type) 
                    + " from " + type_name_to_str(real_left_type));
        }
    } else if (op == MULASSIGN) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            assign_value(left_type, env, name, NUMBER_TYPE, Value(a * b), indexes);
        } else if (real_left_type == STRING_TYPE && real_right_type == NUMBER_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            std::string& a_ref = *a.get();
            a_ref = repeat_str_n_times(a_ref, b);
        } else if (real_left_type == NUMBER_TYPE && real_right_type == STRING_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_right_value.data);
            double b = std::get<double>(real_left_value.data);
            std::string& a_ref = *a.get();
            a_ref = repeat_str_n_times(a_ref, b);
        } else if (real_left_type == ARRAY_TYPE && real_right_type == NUMBER_TYPE) {
            auto a = std::get<std::shared_ptr<Array>>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            Array& a_ref = *a.get();
            a_ref = repeat_arr_n_times(a_ref, b);
        } else if (real_left_type == NUMBER_TYPE && real_right_type == ARRAY_TYPE) {
            auto a = std::get<std::shared_ptr<Array>>(real_right_value.data);
            double b = std::get<double>(real_left_value.data);
            Array& a_ref = *a.get();
            a_ref = repeat_arr_n_times(a_ref, b);
        } else {
            error("Can't multiply " + type_name_to_str(real_left_type) 
                    + " to " + type_name_to_str(real_right_type));
        }
    } else if (op == DIVASSIGN) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            if (b == 0) {
                error("Division by zero");
            }
            assign_value(left_type, env, name, NUMBER_TYPE, Value(a / b), indexes);
        } else {
            error("Can't divide " + type_name_to_str(real_left_type) +
                    " by " + type_name_to_str(real_right_type));
        }
    } else if (op == REMASSIGN) { 
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            if (b == 0) {
                error("Division by zero");
            }
            assign_value(left_type, env, name, NUMBER_TYPE, Value(std::fmod(a, b)), indexes);
        } else {
            error("Can't divide " + type_name_to_str(real_left_type) +
                    " by " + type_name_to_str(real_right_type));
        }
    } else if (op == POWERASSIGN) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            assign_value(left_type, env, name, NUMBER_TYPE, Value(std::pow(a, b)), indexes);
        } else {
            error("Can't put " + type_name_to_str(real_left_type) +
                    " in the power of " + type_name_to_str(real_right_type));
        }
    } else {
        error("Bad error");
    }

    if (left_type == VAR_TYPE) {
        std::pair<TypeName, Value> result;
        try {
            result = env->get(name);
        } catch (const std::runtime_error& ex) {
            error(ex.what());
        }
        return result;
    }
    std::pair<TypeName, Value> result;
    try {
        result = env->get_item(name, indexes);
    } catch (const std::runtime_error& ex) {
        error(ex.what());
    }
    return result;
}

std::pair<TypeName, Value> Executor::handle_bin_op(const std::pair<TypeName, Value>& left,
                                                const std::pair<TypeName, Value>& right,
                                                TokenType op, std::shared_ptr<Environment>& env) {

    auto real_left = get_value(left, env);
    TypeName real_left_type = real_left.first;
    Value real_left_value = real_left.second;
    
    auto real_right = get_value(right, env);
    TypeName real_right_type = real_right.first;
    Value real_right_value = real_right.second;

    if (op == PLUS) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            return std::make_pair(NUMBER_TYPE, Value(a + b));
        } else if (real_left_type == STRING_TYPE && real_right_type == STRING_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
            auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
            std::string new_string = (*a.get()) + (*b.get());
            auto ptr = std::make_shared<std::string>(std::move(new_string));
            return std::make_pair(STRING_TYPE, Value(std::move(ptr)));
        } else if (real_left_type == ARRAY_TYPE && real_right_type == ARRAY_TYPE) {
            auto a = std::get<std::shared_ptr<Array>>(real_left_value.data);
            auto b = std::get<std::shared_ptr<Array>>(real_right_value.data);
            Array& a_ref = *a.get();
            Array& b_ref = *b.get();
            Array new_array;
            new_array.reserve(a_ref.size() + b_ref.size());
            new_array.insert(new_array.end(), a_ref.begin(), a_ref.end());
            new_array.insert(new_array.end(), b_ref.begin(), b_ref.end());
            auto ptr = std::make_shared<Array>(std::move(new_array));
            return std::make_pair(ARRAY_TYPE, Value(std::move(ptr)));
        } else {
            error("Can't add " + type_name_to_str(real_left_type) + " to " + type_name_to_str(real_right_type));
        }
    } else if (op == MINUS) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            return std::make_pair(NUMBER_TYPE, Value(a - b));
        } else if (real_left_type == STRING_TYPE && real_right_type == STRING_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
            auto b = std::get<std::shared_ptr<std::string>>(real_right_value.data);
            std::string& a_ref = *a.get();
            std::string& b_ref = *b.get();
            if ((a_ref.size() >= b_ref.size())) {
                std::string suffix = a_ref.substr(a_ref.size() - b_ref.size());
                if (suffix == b_ref) {
                    std::string new_string = a_ref.substr(0, a_ref.size() - b_ref.size());
                    auto ptr = std::make_shared<std::string>(std::move(new_string));
                    return std::make_pair(STRING_TYPE, Value(std::move(ptr)));
                }
            }
            return real_left;
        } else {
            error("Can't substract " + type_name_to_str(real_right_type) 
                    + " from " + type_name_to_str(real_left_type));
        }
    } else if (op == MUL) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            return std::make_pair(NUMBER_TYPE, Value(a * b));
        } else if (real_left_type == STRING_TYPE && real_right_type == NUMBER_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            std::string& a_ref = *a.get();
            std::string repeated_string = repeat_str_n_times(a_ref, b);
            auto arr_ptr = std::make_shared<std::string>(std::move(repeated_string));
            return std::make_pair(STRING_TYPE, Value(std::move(arr_ptr)));
        } else if (real_left_type == NUMBER_TYPE && real_right_type == STRING_TYPE) {
            auto a = std::get<std::shared_ptr<std::string>>(real_right_value.data);
            double b = std::get<double>(real_left_value.data);
            std::string& a_ref = *a.get();
            std::string repeated_string = repeat_str_n_times(a_ref, b);
            auto arr_ptr = std::make_shared<std::string>(std::move(repeated_string));
            return std::make_pair(STRING_TYPE, Value(std::move(arr_ptr)));
        } else if (real_left_type == ARRAY_TYPE && real_right_type == NUMBER_TYPE) {
            auto a = std::get<std::shared_ptr<Array>>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            Array& a_ref = *a.get();
            Array repeated_array = repeat_arr_n_times(a_ref, b);
            auto arr_ptr = std::make_shared<Array>(std::move(repeated_array));
            return std::make_pair(ARRAY_TYPE, Value(std::move(arr_ptr)));
        } else if (real_left_type == NUMBER_TYPE && real_right_type == ARRAY_TYPE) {
            auto a = std::get<std::shared_ptr<Array>>(real_right_value.data);
            double b = std::get<double>(real_left_value.data);
            Array& a_ref = *a.get();
            Array repeated_array = repeat_arr_n_times(a_ref, b);
            auto arr_ptr = std::make_shared<Array>(std::move(repeated_array));
            return std::make_pair(ARRAY_TYPE, Value(std::move(arr_ptr)));
        } else {
            error("Can't multiply " + type_name_to_str(real_left_type) 
                    + " to " + type_name_to_str(real_right_type));
        }
    } else if (op == DIV) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            if (b == 0) {
                error("Division by zero");
            }
            return std::make_pair(NUMBER_TYPE, Value(a / b));
        } else {
            error("Can't divide " + type_name_to_str(real_left_type) +
                    " by " + type_name_to_str(real_right_type));
        }
    } else if (op == REM) { 
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            if (b == 0) {
                error("Division by zero");
            }
            return std::make_pair(NUMBER_TYPE, Value(std::fmod(a, b)));
        } else {
            error("Can't divide " + type_name_to_str(real_left_type) +
                    " by " + type_name_to_str(real_right_type));
        }
    } else if (op == POWER) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            return std::make_pair(NUMBER_TYPE, Value(std::pow(a, b)));
        } else {
            error("Can't put " + type_name_to_str(real_left_type) +
                    " in the power of " + type_name_to_str(real_right_type));
        }
    } else if (op == EQUAL) {
        bool result = handle_equal(real_left_type, real_left_value, 
                                        real_right_type, real_right_value);
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(result)));
    } else if (op == UNEQUAL) {
        bool result = handle_equal(real_left_type, real_left_value, 
                                        real_right_type, real_right_value);
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(!result)));
    } else if (op == LESS) {
        bool result = handle_less(real_left_type, real_left_value, 
                                        real_right_type, real_right_value);
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(result)));
    } else if (op == GOE) {
        bool result = handle_less(real_left_type, real_left_value, 
                                        real_right_type, real_right_value);
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(!result)));
    } else if (op == LOE) {
        bool result = handle_loe(real_left_type, real_left_value, 
                                        real_right_type, real_right_value);
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(result)));
    } else if (op == GREATER) {
        bool result = handle_loe(real_left_type, real_left_value, 
                                        real_right_type, real_right_value);
        return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(!result)));
    } else if (op == AND) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(a && b)));
        } else {
            error("Can't put " + type_name_to_str(real_left_type) +
                    " in the power of " + type_name_to_str(real_right_type));
        }
    } else if (op == OR) {
        if (real_left_type == NUMBER_TYPE && real_right_type == NUMBER_TYPE) {
            double a = std::get<double>(real_left_value.data);
            double b = std::get<double>(real_right_value.data);
            return std::make_pair(NUMBER_TYPE, Value(static_cast<double>(a || b)));
        } else {
            error("Can't put " + type_name_to_str(real_left_type) +
                    " in the power of " + type_name_to_str(real_right_type));
        }
    } else {
        error("Bad error :(");
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}

std::pair<TypeName, Value> Executor::visit_node(const node_ptr& node, std::shared_ptr<Environment>& env) {
    cur_line_ = node->line;
    if (auto d = dynamic_cast<BinOpNode*>(node.get())) {
        std::pair<TypeName, Value> left = visit_node(d->left, env);
        std::pair<TypeName, Value> right = visit_node(d->right, env);
        if (is_assign_oper(d->op)) {
            return handle_assign(left, right, d->op, env);
        } else {
            return handle_bin_op(left, right, d->op, env);
        }
    } else if (auto d = dynamic_cast<ProgramNode*>(node.get())) {
        for (auto& node : (d->children)) {
            std::pair<TypeName, Value> result = visit_node(node, env);
            if ((result.first == BREAK_TYPE) ||
                (result.first == CONTINUE_TYPE)) {
                error(type_name_to_str(result.first) + " is beyond a cycle body");
            } else if (result.first == RETURN_TYPE) {
                error(type_name_to_str(result.first) + " is beyond a function body");
            } else if (result.first == VAR_TYPE) {
                env->get(std::get<std::string>(result.second.data));
            } else if (result.first == L_ITEM_TYPE) {
                auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                env->get_item(pair.second, pair.first);
            }
        }
    } else if (auto d = dynamic_cast<VarNode*>(node.get())) {
        return std::make_pair(VAR_TYPE, Value(d->name));
    } else if (auto d = dynamic_cast<LValueItemNode*>(node.get())) {
        std::vector<double> indexes;
        for (auto& i : d->index_vector) {
            auto index_pair = get_value(visit_node(i, env), env);
            if (index_pair.first != NUMBER_TYPE) {
                error("Item index must be number, not " + type_name_to_str(index_pair.first));
            }
            double index = std::get<double>(index_pair.second.data);
            double rounded = std::round(index);
            if (index != rounded) {
                error("Item index must be integer");
            }
            indexes.push_back(rounded);
        }
        return std::make_pair(L_ITEM_TYPE, Value(std::make_pair(indexes, d->name)));
    } else if (auto d = dynamic_cast<RValueItemNode*>(node.get())) {
        auto index_pair = get_value(visit_node(d->index, env), env);
        if (index_pair.first != NUMBER_TYPE) {
            error("Item index must be number, not " + type_name_to_str(index_pair.first));
        }
        double index = std::get<double>(index_pair.second.data);
        double rounded = std::round(index);
        if (index != rounded) {
            error("Item index must be integer");
        }

        auto callee_pair = visit_node(d->callee, env);
        if (callee_pair.first == ARRAY_TYPE) {
            auto& ptr = std::get<std::shared_ptr<Array>>(callee_pair.second.data);
            Array& array = *ptr.get();
            size_t pos_index = get_index(rounded, array.size());
            return array[pos_index];
        } else if (callee_pair.first == STRING_TYPE) {
            auto& ptr = std::get<std::shared_ptr<std::string>>(callee_pair.second.data);
            std::string& string = *ptr.get();
            size_t pos_index = get_index(rounded, string.size());
            std::string new_string = std::string(1, string[pos_index]);
            auto str_ptr = std::make_shared<std::string>(std::move(new_string));
            return std::make_pair(STRING_TYPE, Value(std::move(str_ptr)));
        } else {
            error("Item access is supported only for arrays and strings");
        }
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<NumNode*>(node.get())) {
        return std::make_pair(NUMBER_TYPE, Value(d->value));
    } else if (auto d = dynamic_cast<StringNode*>(node.get())) {
        auto str_ptr = std::make_shared<std::string>(d->value);
        return std::make_pair(STRING_TYPE, Value(std::move(str_ptr)));
    } else if (auto d = dynamic_cast<ArrayNode*>(node.get())) {
        Array array;
        for (auto& child : d->value) {
            auto real_value = get_value(visit_node(child, env), env);
            array.push_back(std::move(real_value));
        }
        auto array_ptr = std::make_shared<Array>(std::move(array));
        return std::make_pair(ARRAY_TYPE, Value(std::move(array_ptr)));
    } else if (auto d = dynamic_cast<FuncNode*>(node.get())) {
        FuncType func;
        for (auto& child : d->parameters) {
            func.params.push_back(child.name);
        }
        func.body = d->body;
        func.parent_env = env;
        auto func_ptr = std::make_shared<FuncType>(std::move(func));
        return std::make_pair(FUNCTION_TYPE, Value(std::move(func_ptr)));
    } else if (auto d = dynamic_cast<ForCycleNode*>(node.get())) {
        std::string& name = d->var->name;
        auto sequence = get_value(visit_node(d->sequence, env), env);
        if (sequence.first == STRING_TYPE) {
            auto& string_ptr = std::get<std::shared_ptr<std::string>>(sequence.second.data);
            std::string& string_seq = *string_ptr.get();
            bool break_flag = false;
            for (char i : string_seq) {
                auto symb_ptr = std::make_shared<std::string>(std::string(1, i));
                env->initialize(name, STRING_TYPE, Value(std::move(symb_ptr)));
                for (auto& child : d->body) {
                    auto result = visit_node(child, env);
                    if (result.first == CONTINUE_TYPE) {
                        break;
                    } else if (result.first == BREAK_TYPE) {
                        break_flag = true;
                        break;
                    } else if (result.first == RETURN_TYPE) {
                        return result;
                    } else if (result.first == VAR_TYPE) {
                        env->get(std::get<std::string>(result.second.data));
                    } else if (result.first == L_ITEM_TYPE) {
                        auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                        env->get_item(pair.second, pair.first);
                    }
                }
                if (break_flag) {
                    break;
                }
            }
        } else if (sequence.first == ARRAY_TYPE) {
            auto& array_ptr = std::get<std::shared_ptr<Array>>(sequence.second.data);
            Array& array = *array_ptr.get();
            bool break_flag = false;
            for (auto& i : array) {
                env->initialize(name, i.first, i.second);
                for (auto& child : d->body) {
                    auto result = visit_node(child, env);
                    if (result.first == CONTINUE_TYPE) {
                        break;
                    } else if (result.first == BREAK_TYPE) {
                        break_flag = true;
                        break;
                    } else if (result.first == RETURN_TYPE) {
                        return result;
                    } else if (result.first == VAR_TYPE) {
                        env->get(std::get<std::string>(result.second.data));
                    } else if (result.first == L_ITEM_TYPE) {
                        auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                        env->get_item(pair.second, pair.first);
                    }
                }
                if (break_flag) {
                    break;
                }
            }
        } else {
            error(type_name_to_str(sequence.first) + " can't be a for cycle sequence");
        }
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<WhileCycleNode*>(node.get())) {
        auto condition_pair = get_value(visit_node(d->condition, env), env);
        bool condition = to_bool(condition_pair);
        bool break_flag = false;
        while (condition) {
            for (auto& child : d->body) {
                auto result = visit_node(child, env);
                if (result.first == CONTINUE_TYPE) {
                    break;
                } else if (result.first == BREAK_TYPE) {
                    break_flag = true;
                    break;
                } else if (result.first == RETURN_TYPE) {
                    return result;
                } else if (result.first == VAR_TYPE) {
                    env->get(std::get<std::string>(result.second.data));
                } else if (result.first == L_ITEM_TYPE) {
                    auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                    env->get_item(pair.second, pair.first);
                }
            }
            if (break_flag) {
                break;
            }
            condition_pair = get_value(visit_node(d->condition, env), env);
            condition = to_bool(condition_pair);
        }
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<IfNode*>(node.get())) {
        auto condition_pair = get_value(visit_node(d->condition, env), env);
        bool condition = to_bool(condition_pair);
        if (condition) {
            for (auto& child : d->then_branch) {
                auto result = visit_node(child, env);
                if ((result.first == CONTINUE_TYPE) ||
                    (result.first == BREAK_TYPE) ||
                    (result.first == RETURN_TYPE)) {
                    return result;
                } else if (result.first == VAR_TYPE) {
                    env->get(std::get<std::string>(result.second.data));
                } else if (result.first == L_ITEM_TYPE) {
                    auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                    env->get_item(pair.second, pair.first);
                }
            }
        } else {
            bool branch_choosen = false;
            for (auto& branch : d->else_if_branches) {
                condition_pair = get_value(visit_node(branch.first, env), env);
                condition = to_bool(condition_pair);
                if (condition) {
                    for (auto& child : branch.second) {
                        auto result = visit_node(child, env);
                        if ((result.first == CONTINUE_TYPE) ||
                            (result.first == BREAK_TYPE) ||
                            (result.first == RETURN_TYPE)) {
                            return result;
                        } else if (result.first == VAR_TYPE) {
                            env->get(std::get<std::string>(result.second.data));
                        } else if (result.first == L_ITEM_TYPE) {
                            auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                            env->get_item(pair.second, pair.first);
                        }
                    }
                    branch_choosen = true;
                    break;
                }
            }
            if (!branch_choosen) {
                for (auto& child : d->else_branch) {
                    auto result = get_value(visit_node(child, env), env);
                    if ((result.first == CONTINUE_TYPE) ||
                        (result.first == BREAK_TYPE) ||
                        (result.first == RETURN_TYPE)) {
                        return result;
                    } else if (result.first == VAR_TYPE) {
                        env->get(std::get<std::string>(result.second.data));
                    } else if (result.first == L_ITEM_TYPE) {
                        auto pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                        env->get_item(pair.second, pair.first);
                    }
                }
            }
        }
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<BreakNode*>(node.get())) {
        return std::make_pair(BREAK_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<ContinueNode*>(node.get())) {
        return std::make_pair(CONTINUE_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<ReturnNode*>(node.get())) {
        auto pair = get_value(visit_node(d->return_expr, env), env);
        auto return_pair = value_to_return_value(std::move(pair));
        return std::make_pair(RETURN_TYPE, Value(std::move(return_pair)));
    } else if (auto d = dynamic_cast<UnaryNode*>(node.get())) {
        auto operand = get_value(visit_node(d->operand, env), env);
        if (d->op == NOT) {
            if (operand.first != NUMBER_TYPE) {
                error("Can't apply 'not' to " + type_name_to_str(operand.first));
            }
            double number = std::get<double>(operand.second.data);
            if (number) {
                return std::make_pair(NUMBER_TYPE, Value(0.0));
            } else {
                return std::make_pair(NUMBER_TYPE, Value(1.0));
            }
        } else if (d->op == MINUS) {
            if (operand.first != NUMBER_TYPE) {
                error("Can't apply unary minus to " + type_name_to_str(operand.first));
            }
            double number = std::get<double>(operand.second.data);
            return std::make_pair(NUMBER_TYPE, Value(-number));
        } else if (d->op == PLUS) {
            if (operand.first != NUMBER_TYPE) {
                error("Can't apply unary plus to " + type_name_to_str(operand.first));
            }
            return operand;
        } else {
            error("Bad error :(");
        }
    } else if (auto d = dynamic_cast<CallNode*>(node.get())) {
        auto callee = visit_node(d->callee, env);
        std::string name;
        if (callee.first == VAR_TYPE) {
            name = std::get<std::string>(callee.second.data);
            if (is_std_func(name)) {
                std::vector<std::pair<TypeName, Value>> args;
                for (auto& arg : d->arguments) {
                    auto value = get_value(visit_node(arg, env), env);
                    args.push_back(value);
                }
                return execute_std_func(name, args, env);
            }
        } else {
            func_counter_++;
            name = "Unlabled_function_" + std::to_string(func_counter_);
        }
        auto real_callee = get_value(callee, env);
        if (real_callee.first != FUNCTION_TYPE) {
            error("Can't call " + type_name_to_str(callee.first));
        }
        auto& func_ptr = std::get<std::shared_ptr<FuncType>>(real_callee.second.data);
        FuncType& func = *func_ptr.get();
        if (func.params.size() != d->arguments.size()) {
            error("Incorrect number of arguments to call function '" + name + 
                    "': expected " + std::to_string(func.params.size()) + 
                    ", but " + std::to_string(d->arguments.size()) + " given");
        }
        auto inner_env = std::make_shared<Environment>(name, func.parent_env);
        inner_env->initialize(name, FUNCTION_TYPE, real_callee.second);
        for (int i = 0; i < func.params.size(); ++i) {
            auto pair = get_value(visit_node(d->arguments[i], env), env);
            inner_env->initialize(func.params[i], pair.first, pair.second);
        }

        for (auto& child : func.body) {
            auto result = visit_node(child, inner_env);
            if ((result.first == CONTINUE_TYPE) ||
                (result.first == BREAK_TYPE)) {
                return result;
            } else if (result.first == RETURN_TYPE) {
                auto& return_value = std::get<std::pair<TypeName, ReturnValueType>>(result.second.data);
                return return_value_to_value(std::move(return_value));
            } else if (result.first == VAR_TYPE) {
                inner_env->get(std::get<std::string>(result.second.data));
            } else if (result.first == L_ITEM_TYPE) {
                auto& pair = std::get<std::pair<std::vector<double>, std::string>>(result.second.data);
                inner_env->get_item(pair.second, pair.first);
            }
        }
    } else if (auto d = dynamic_cast<SliceNode*>(node.get())) {
        auto callee = get_value(visit_node(d->callee, env), env);
        auto left = get_value(visit_node(d->first, env), env);
        auto right = get_value(visit_node(d->last, env), env);
        if (left.first != NUMBER_TYPE && left.first != EMPTY_TYPE) {
            error("Slice boundaries must be numbers, not " + type_name_to_str(left.first));
        } else if (right.first != NUMBER_TYPE && right.first != EMPTY_TYPE) {
            error("Slice boundaries must be numbers, not " + type_name_to_str(right.first));
        }
        if (callee.first == STRING_TYPE) {
            auto& str_ptr = std::get<std::shared_ptr<std::string>>(callee.second.data);
            std::string& str = *str_ptr.get();
            size_t left_num;
            size_t right_num;
            if (left.first == EMPTY_TYPE) {
                left_num = 0;
            } else if (left.first == NUMBER_TYPE){
                double left_double = std::get<double>(left.second.data);
                left_num = get_index(left_double, str.size());
            } else {
                error("Slice borders can be only numbers, not " + type_name_to_str(left.first));
            }
            if (right.first == EMPTY_TYPE) {
                right_num = str.size();
            } else if (right.first == NUMBER_TYPE) {
                double right_double = std::get<double>(right.second.data);
                right_num = get_index(right_double, str.size());
            } else {
                error("Slice borders can be only numbers, not " + type_name_to_str(right.first));
            }
            std::string new_str;
            if (left_num >= right_num) {
                new_str = "";
            }
            new_str = str.substr(left_num, right_num - left_num);
            auto new_ptr = std::make_shared<std::string>(std::move(new_str));
            return std::make_pair(STRING_TYPE, Value(std::move(new_ptr)));
        } else if (callee.first == ARRAY_TYPE) {
            auto& arr_ptr = std::get<std::shared_ptr<Array>>(callee.second.data);
            Array& arr = *arr_ptr.get();
            size_t left_num;
            size_t right_num;
            if (left.first == EMPTY_TYPE) {
                left_num = 0;
            } else if (left.first == NUMBER_TYPE){
                double left_double = std::get<double>(left.second.data);
                left_num = get_slice_boundary(left_double, arr.size());
            } else {
                error("Slice borders can be only numbers, not " + type_name_to_str(left.first));
            }
            if (right.first == EMPTY_TYPE) {
                right_num = arr.size();
            } else if (right.first == NUMBER_TYPE) {
                double right_double = std::get<double>(right.second.data);
                right_num = get_slice_boundary(right_double, arr.size());
            } else {
                error("Slice borders can be only numbers, not " + type_name_to_str(right.first));
            }
            Array new_array;
            if (left_num >= right_num) {
                new_array = {};
            }
            new_array = Array(arr.begin() + left_num, arr.begin() + right_num);
            auto ptr = std::make_shared<Array>(std::move(new_array));
            return std::make_pair(ARRAY_TYPE, Value(std::move(ptr)));
        }
    } else if (auto d = dynamic_cast<NoOp*>(node.get())) {
        return std::make_pair(EMPTY_TYPE, Value(std::monostate{}));
    } else if (auto d = dynamic_cast<NilNode*>(node.get())) {
        return std::make_pair(NIL_TYPE, Value(std::monostate{}));
    } else {
        error("Bad error :((");
    }
    return std::make_pair(NIL_TYPE, Value(std::monostate{}));
}