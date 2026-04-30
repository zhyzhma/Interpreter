#include <lib/interpreter.h>
#include <gtest/gtest.h>

TEST(FuncSuite, SimpleReturn) {
    std::string code = R"(
        f = function(x) return x * 2 end function
        println(f(5))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "10\n");
}

TEST(FuncSuite, PassFunction) {
    std::string code = R"(
        apply = function(fn, v) return fn(v) end function
        inc = function(x) return x + 1 end function
        println(apply(inc, 9))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "10\n");
}

TEST(FuncSuite, NestedDefinition) {
    std::string code = R"(
        outer = function(a)
          inner = function(b) return a + b end function
          return inner(5)
        end function
        println(outer(2))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "7\n");
}

TEST(FuncSuite, Recursion) {
    std::string code = R"(
        fact = function(n)
          if n <= 1 then return 1 end if
          return n * fact(n - 1)
        end function
        print(fact(5))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "120");
}

TEST(FuncSuite, EmptyReturn) {
    std::string code = R"(
        f = function() return end function
        println(f())
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "nil\n");
}

TEST(FuncSuite, NoReturn) {
    std::string code = R"(
        f = function() a = 1 end function
        print(f())
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "nil");
}

TEST(FuncSuite, MissingArg) {
    std::string code = R"(
        f = function(x, y) return x + y end function
        f(1)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
}

TEST(FuncSuite, ReassignFunction) {
    std::string code = R"(
        f = function(x) return x end function
        g = f
        println(g(42))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "42\n");
}

TEST(FuncSuite, FunctionInList) {
    std::string code = R"(
        f = function(x) return x*2 end function
        lst = [f, f]
        println(lst[0](3))
        println(lst[1](4))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "6\n8\n");
}

TEST(FuncSuite, CallNonFunction) {
    std::string code = R"(
        x = 5
        x()
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
}

TEST(FuncSuite, Closure) {
    std::string code = R"(
        test = function()
        a = 1
        foo = function() 
            println(a += 2)
        end function
        
        foo()
        a = 4
        foo()
        return foo
        end function

        a = 3
        aaa = test()  // 3, 6
        aaa()  // 8
        aaa()  // 10
        bbb = test()  // 3, 6
        bbb()  // 8
        aaa()  // 12
        print(a)
    )";

    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "3\n6\n8\n10\n3\n6\n8\n12\n3");
}