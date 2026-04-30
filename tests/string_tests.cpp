#include <lib/interpreter.h>
#include <gtest/gtest.h>


TEST(StringTestSuite, Concat) {
    std::string code = R"(
        s = "Hello, " + "World"
        s += "!"
        print(s)
    )";
    
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "Hello, World!");
}

TEST(StringTestSuite, SubtractSuffix) {
    std::string code = R"(
        s = "foobar" - "bar"
        print(s)
    )";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "foo");
}

TEST(StringTestSuite, Repeat) {
    std::string code = R"(
        s = "ab" * 3
        println(s)
    )";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "ababab\n");
}

TEST(StringTestSuite, Indexing) {
    std::string code = R"(
        s = "xyz"
        print(s[0] + " " + s[-1])
    )";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "x z");
}

TEST(StringSuite, Slices) {
    std::string code = R"(
        s = "abcdef"
        println(s[:3] + " " + s[3:] + " " + s[1:4])
    )";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "abc def bcd\n");
}

TEST(StringSuite, FullSlice) {
    std::string code = R"(
        s1 = "hi"
        s2 = s1[:]
        s2 += "!"
        println(s1 + " " + s2)
    )";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "hi hi!\n");
}

TEST(StringSuite, Comparison) {
    std::string code = R"(
        print("a" < "b")
        print("z" == "z")
        print("abc" > "ab")
    )";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), "111");
}

TEST(StringSuite, Escapes) {
    std::string code = R"(
        s = "Line1\nLine2\t\"Quote\"\\"
        println(s)
    )";
    std::string want = "Line1\nLine2\t\"Quote\"\\\n";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), want);
}

TEST(StringSuite, InvalidStringOp) {
    std::string code = R"(
        s = "a" * "b"
    )";
    std::ostringstream out;
    EXPECT_FALSE(interpret(std::istringstream(code), out));
}

TEST(StringSuite, SliceAndIndex) {
    std::string code = R"(
        s = "kirill vodu zhyzhma"
        println(s[7:11][0][0])
        println("kirill vodu zhyzhma"[7:11][0][0])
        print("kirill vodu zhyzhma"[0][0][0:])
    )";
    std::string want = "v\nv\nk";
    std::ostringstream out;
    ASSERT_TRUE(interpret(std::istringstream(code), out));
    EXPECT_EQ(out.str(), want);
}