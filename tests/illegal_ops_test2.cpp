#include <lib/interpreter.h>
#include <gtest/gtest.h>

TEST(IllegalOperationsSuite, NoEndQuote) {
    std::string code = R"(
    // No end quote
    s = "Hello, World
    println(s)
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello, World"));
}

TEST(IllegalOperationsSuite, NoEscapingQuote) {
    std::string code = R"(
    s = "Some "string" type"
    println(s)
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Some \"string\" type"));
}

TEST(IllegalOperationsSuite, UndefinedVarsInIfElse) {
    std::string code = R"(
    if (false) then
        undefined_var
    else 
        print("Hello")
    end if
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_TRUE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, UndefinedVars) {
    std::string code = R"(
    kirill
    print("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, UndefinedVarsInArray) {
    std::string code = R"(
    array = [2, 4, kirill]
    print("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, UndefinedVarsInArray2) {
    std::string code = R"(
    array = [2, 4, array]
    print("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, UndefinedVarsInFunction) {
    std::string code = R"(
    func = function() 
        kirill
    end function
    func()
    print("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, UndefinedVarsInForCycle) {
    std::string code = R"(
    for i in [1]
        kirill
    end for
    print("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, UndefinedVarsInWhileCycle) {
    std::string code = R"(
    a = 0
    while (a == 0)
        kirill
        a += 1
    end while
    print("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, NoEndFunction) {
    std::string code = R"(
    myFunc = function(a, b)
    result = a + b
    return result
    // no end function
    println(myFunc(2, 3))
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, NoOperand) {
    std::string code =  R"(
    a = 5
    b = 3
    c = a +
    b
    println("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, NoOperand2) {
    std::string code =  R"(
    a = 5
    b = 3
    c =
    b
    println("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, MissThen) {
    std::string code =  R"(
    x = 5
    if x > 0
    println("Positive")
    end if
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Positive"));
}

TEST(IllegalOperationsSuite, CommentInsideIdentifier) {
    std::string code =  R"(
    my//commentVar = 10
    println(my//commentVar)
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("10"));
}

TEST(IllegalOperationsSuite, IncorrectListSyntax) {
    std::string code =  R"(
    list = [1 2, 3];
    println(list);
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("[1, 2, 3]"));
}

TEST(IllegalOperationsSuite, InvalidAssignmentTarget) {
    std::string code =   R"(
    100 = 3
    println("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

TEST(IllegalOperationsSuite, Semicolon) {
    std::string code =   R"(
    x = 100;
    println("Hello")
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with("Hello"));
}

