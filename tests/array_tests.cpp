#include <lib/interpreter.h>
#include <gtest/gtest.h>

TEST(ArraySuite, ConcatLists) {
    std::string code = R"(
        l = [1,2] + [3,4]
        print(len(l))
        print(" ")
        print(l)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "4 [1, 2, 3, 4]");
}

TEST(ArraySuite, RepeatList) {
    std::string code = R"(
        l = [0] * 3
        print(l)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "[0, 0, 0]");
}

TEST(ArraySuite, IndexingList) {
    std::string code = R"(
        l = ["a","b","c"]
        println(l[0])
        println(l[-1])
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "a\nc\n");
}

TEST(ArraySuite, ListSlices) {
    std::string code = R"(
        l = [1,2,3,4,5]
        println(l[:2])
        println(l[2:])
        println(l[1:4])
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "[1, 2]\n[3, 4, 5]\n[2, 3, 4]\n");
}

TEST(ArraySuite, PushPop) {
    std::string code = R"(
        l = []
        push(l, 10)
        push(l, 20)
        println(pop(l))
        println(pop(l))
        println(len(l))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "20\n10\n0\n");
}

TEST(ArraySuite, InsertRemove) {
    std::string code = R"(
        l = [1,3]
        insert(l, 1, 2)   // [1,2,3]
        remove(l, 0)      // removes 1
        println(l)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "[2, 3]\n");
}

TEST(ArraySuite, RangeSort) {
    std::string code = R"(
        l = range(5, 0, -1)   // [5,4,3,2,1]
        sort(l)
        println(l)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "[1, 2, 3, 4, 5]\n");
}

TEST(ArraySuite, MixedTypeCompare) {
    std::string code = R"(
        l = [1, "a", nil]
        println(len(l))
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "3\n");
}

TEST(ArraySuite, IndexOutOfBounds) {
    std::string code = R"(
        l = [1,2]
        print(l[5])
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
}

TEST(ArraySuite, InvalidListOp) {
    std::string code = R"(
        [1,2] - [2]
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
}

TEST(ArraySuite, TwoDimentionalArray) {
    std::string code = R"(
        l = [[1, 2, 3], [3, 2, 1], [0, 9, 8]]
        println(l[1][1:][0])
        println([[1, 2, 3], [3, 2, 1], [0, 9, 8]][2][1:][0])
        l[2][1] = 13
        print(l)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "2\n9\n[[1, 2, 3], [3, 2, 1], [0, 13, 8]]");
}

TEST(ArraySuite, StringArray) {
    std::string code = R"(
        l = ["kirill", "vodu", "zhmyzhma"]
        println(l[1][1:][0])
        println(["kirill", "vodu", "zhmyzhma"][2][1:][0])
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "o\nh\n");
}

TEST(ArraySuite, NegativeSlices) {
    std::string code = R"(
        a = ["k", "i", "r", "i", "l", "l"]
        print(a[-5:-1])
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "[i, r, i, l]");
}