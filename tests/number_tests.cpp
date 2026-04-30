#include <lib/interpreter.h>
#include <gtest/gtest.h>

TEST(NumberTestSuite, ComplexIfArithmeticLogic) {
    std::string code = R"(
        a = 5 * 3 - 2      // 13
        b = a ^ 2 % 7      // 13^2 = 169 % 7 = 1
        c = (a + b)
        c /= 2    // (13 + 1) / 2 = 7
        if a > b and c == 7 then
            print("OK")
        else
            print("FAIL")
        end if
    )";

    std::string expected = "OK";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(NumberTestSuite, UnaryAndScientificNotation) {
    std::string code = R"(
        x = -1.5e1       // -15.0
        y = +2.0E0       // +2.0
        z = x + y ^ 2    // y^2 = 4, x + 4 = -11
        w = -z * +3      // -(-11) * 3 = 33
        if w == 33 and z < 0 then
            print("PASS")
        else
            print("FAIL")
        end if
    )";

    std::string expected = "PASS";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(NumberTestSuite, UnaryMinusPrecedence) {
    std::string code = R"(
        a = -2 ^ 2          // should parse as -(2^2) = -4
        b = (-2) ^ 2        // (-2)^2 = 4
        if a == -4 and b == 4 then
            print("UOK")
        else
            print("UFAIL")
        end if
    )";

    std::string expected = "UOK";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(NumberTestSuite, ComplicatedPrecedence) {
    std::string code = R"(
        a = -2 ^ 2          // should parse as -(2^2) = -4
        b = (-2) ^ 2        // (-2)^2 = 4
        if a == -4 and b == 4 then
            print("UOK")
        else
            print("UFAIL")
        end if
    )";

    std::string expected = "UOK";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(NumberTestSuite, InvalidOperatorTypes) {
    std::ostringstream output;
    std::istringstream code1("1 + nil");
    std::istringstream code2("1 + \"foo\"");
    std::istringstream code3("1 / 0");
    std::istringstream code4("1 % 0");
    ASSERT_FALSE(interpret(code1, output));
    ASSERT_FALSE(interpret(code2, output));
    ASSERT_FALSE(interpret(code3, output));
    ASSERT_FALSE(interpret(code4, output));
}

TEST(NumberTestSuite, Comparing) {
    std::string code = R"(
        a = 5 > 2
        b = 5 < 2
        c = 5 == 5
        d = 5 != 5
        e = 3 <= 3
        f = 4 >= 5
        g = nil == 3
        h = nil == nil

        if a and not b and c and not d and e and not f and not g and h then
            print("UOK")
        else
            print("UFAIL")
        end if
    )";

    std::string expected = "UOK";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}









