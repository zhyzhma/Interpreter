#include "interpreter.h"

bool interpret(const std::istream& input, std::ostream& output) {
    Executor executor(input, output);
    try {
        executor.execute();
    } catch (const std::runtime_error& ex) {
        output << ex.what();
        return false;
    }
    return true;
}