#include <cmath>
#include <stdexcept>
#include <string>

#include "ads/expression.hpp"
#include "test_framework.hpp"

using ads::evaluate_postfix;
using ads::infix_to_postfix;

TEST_CASE(infix_fully_parenthesised_input) {
    CHECK_EQ(infix_to_postfix("( 2 + ( 3 * 4 ) )"), std::string("2 3 4 * +"));
    CHECK_EQ(infix_to_postfix("( ( 1 + 2 ) * ( 3 - 4 ) )"), std::string("1 2 + 3 4 - *"));
    CHECK_EQ(infix_to_postfix("( 7 )"), std::string("7"));
}

TEST_CASE(infix_precedence_and_associativity) {
    CHECK_EQ(infix_to_postfix("2 + 3 * 4"), std::string("2 3 4 * +"));
    CHECK_EQ(infix_to_postfix("2 * 3 + 4"), std::string("2 3 * 4 +"));
    CHECK_EQ(infix_to_postfix("a - b - c"), std::string("a b - c -"));   // left-associative
    CHECK_EQ(infix_to_postfix("a / b * c"), std::string("a b / c *"));
    CHECK_EQ(infix_to_postfix("a ^ b ^ c"), std::string("a b c ^ ^"));   // right-associative
    CHECK_EQ(infix_to_postfix("a * b ^ c"), std::string("a b c ^ *"));
    CHECK_EQ(infix_to_postfix("( a + b ) * c"), std::string("a b + c *"));
    CHECK_EQ(infix_to_postfix("a + ( b + c )"), std::string("a b c + +"));
}

TEST_CASE(infix_tokens_need_no_whitespace) {
    CHECK_EQ(infix_to_postfix("2+3*(4-1)"), std::string("2 3 4 1 - * +"));
    CHECK_EQ(infix_to_postfix("  12.5*x_1  "), std::string("12.5 x_1 *"));
}

TEST_CASE(infix_rejects_malformed_expressions) {
    for (const char* bad : {"", "   ", "+", "1 +", "+ 1", "1 + * 2", "1 2", "( 1 + 2", "1 + 2 )", "( )", "1 ( 2 )",
                            "( 1 ) ( 2 )", "1 + $", ".", "1 .. 2", "( 1 + ) 2"}) {
        CHECK_THROWS_AS(infix_to_postfix(bad), std::invalid_argument);
    }
}

TEST_CASE(postfix_evaluation) {
    CHECK_EQ(evaluate_postfix("2 3 4 * +"), 14.0);
    CHECK_EQ(evaluate_postfix("10 4 -"), 6.0);
    CHECK_EQ(evaluate_postfix("9 2 /"), 4.5);
    CHECK_EQ(evaluate_postfix("2 3 2 ^ ^"), 512.0);
    CHECK_EQ(evaluate_postfix("  1.5   2.5 + "), 4.0);
    CHECK_EQ(evaluate_postfix("42"), 42.0);
}

TEST_CASE(postfix_evaluation_errors) {
    CHECK_THROWS_AS(evaluate_postfix("1 0 /"), std::domain_error);
    CHECK_THROWS_AS(evaluate_postfix(""), std::invalid_argument);
    CHECK_THROWS_AS(evaluate_postfix("+"), std::invalid_argument);
    CHECK_THROWS_AS(evaluate_postfix("1 +"), std::invalid_argument);
    CHECK_THROWS_AS(evaluate_postfix("1 2"), std::invalid_argument);
    CHECK_THROWS_AS(evaluate_postfix("1 x +"), std::invalid_argument);
    CHECK_THROWS_AS(evaluate_postfix("1 2x +"), std::invalid_argument);
}

TEST_CASE(infix_to_value_round_trip) {
    CHECK_EQ(evaluate_postfix(infix_to_postfix("2 + 3 * 4")), 14.0);
    CHECK_EQ(evaluate_postfix(infix_to_postfix("( 2 + 3 ) * 4")), 20.0);
    CHECK_EQ(evaluate_postfix(infix_to_postfix("100 / 10 / 5")), 2.0);
    CHECK_EQ(evaluate_postfix(infix_to_postfix("2 ^ 3 ^ 2")), 512.0);
    CHECK_EQ(evaluate_postfix(infix_to_postfix("1 - 2 - 3")), -4.0);
}
