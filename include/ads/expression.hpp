// Infix -> postfix (reverse Polish notation) conversion and evaluation.
#pragma once

#include <cctype>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "array_stack.hpp"
#include "linked_stack.hpp"

namespace ads {

namespace detail {

struct ExprToken {
    enum class Kind { Operand, Operator, LeftParen, RightParen };

    Kind kind;
    std::string text;
    std::size_t position;  ///< offset in the source expression, for error messages
};

inline bool is_operator_char(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '^';
}

inline int precedence(char op) {
    switch (op) {
        case '+':
        case '-':
            return 1;
        case '*':
        case '/':
            return 2;
        default:  // '^'
            return 3;
    }
}

inline bool is_right_associative(char op) {
    return op == '^';
}

[[noreturn]] inline void fail_at(std::string_view message, std::size_t position) {
    throw std::invalid_argument(std::string(message) + " at position " + std::to_string(position));
}

// Splits an infix expression into operands (numbers or identifiers),
// operators and parentheses. Whitespace between tokens is optional.
inline std::vector<ExprToken> tokenize(std::string_view text) {
    std::vector<ExprToken> tokens;
    std::size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
        } else if (c == '(') {
            tokens.push_back({ExprToken::Kind::LeftParen, "(", i++});
        } else if (c == ')') {
            tokens.push_back({ExprToken::Kind::RightParen, ")", i++});
        } else if (is_operator_char(c)) {
            tokens.push_back({ExprToken::Kind::Operator, std::string(1, c), i++});
        } else if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
            const std::size_t start = i;
            bool seen_dot = false;
            while (i < text.size() &&
                   (std::isdigit(static_cast<unsigned char>(text[i])) || (text[i] == '.' && !seen_dot))) {
                seen_dot = seen_dot || text[i] == '.';
                ++i;
            }
            const std::string number(text.substr(start, i - start));
            if (number == ".") {
                fail_at("malformed number", start);
            }
            tokens.push_back({ExprToken::Kind::Operand, number, start});
        } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            const std::size_t start = i;
            while (i < text.size() && (std::isalnum(static_cast<unsigned char>(text[i])) || text[i] == '_')) {
                ++i;
            }
            tokens.push_back({ExprToken::Kind::Operand, std::string(text.substr(start, i - start)), start});
        } else {
            fail_at(std::string("unexpected character '") + c + "'", i);
        }
    }
    return tokens;
}

}  // namespace detail

/// Converts an infix expression to postfix notation with Dijkstra's
/// shunting-yard algorithm; tokens in the result are separated by one space.
///
/// Supports `+ - * / ^`, parentheses, numbers and identifiers. `^` is
/// right-associative, the other operators are left-associative. Unary
/// operators are not supported. Throws std::invalid_argument on malformed
/// input. Time and extra space are O(L) for an expression of L characters.
///
///     infix_to_postfix("( 2 + ( 3 * 4 ) )")  ->  "2 3 4 * +"
///     infix_to_postfix("a-b-c")              ->  "a b - c -"
inline std::string infix_to_postfix(std::string_view infix) {
    using detail::ExprToken;
    const std::vector<ExprToken> tokens = detail::tokenize(infix);

    LinkedStack<ExprToken> operators;  // holds operators and left parentheses
    std::string output;
    auto emit = [&output](const std::string& token) {
        if (!output.empty()) {
            output += ' ';
        }
        output += token;
    };

    bool expect_operand = true;  // true at the start, after '(' and after an operator
    for (const ExprToken& token : tokens) {
        switch (token.kind) {
            case ExprToken::Kind::Operand:
                if (!expect_operand) {
                    detail::fail_at("missing operator before '" + token.text + "'", token.position);
                }
                emit(token.text);
                expect_operand = false;
                break;
            case ExprToken::Kind::LeftParen:
                if (!expect_operand) {
                    detail::fail_at("missing operator before '('", token.position);
                }
                operators.push(token);
                break;
            case ExprToken::Kind::RightParen:
                if (expect_operand) {
                    detail::fail_at("missing operand before ')'", token.position);
                }
                while (!operators.empty() && operators.top().kind != ExprToken::Kind::LeftParen) {
                    emit(operators.pop().text);
                }
                if (operators.empty()) {
                    detail::fail_at("unmatched ')'", token.position);
                }
                operators.pop();  // discard the matching '('
                break;
            case ExprToken::Kind::Operator: {
                if (expect_operand) {
                    detail::fail_at("missing operand before '" + token.text + "'", token.position);
                }
                const char op = token.text[0];
                while (!operators.empty() && operators.top().kind == ExprToken::Kind::Operator) {
                    const char top = operators.top().text[0];
                    const bool pops = detail::precedence(top) > detail::precedence(op) ||
                                      (detail::precedence(top) == detail::precedence(op) &&
                                       !detail::is_right_associative(op));
                    if (!pops) {
                        break;
                    }
                    emit(operators.pop().text);
                }
                operators.push(token);
                expect_operand = true;
                break;
            }
        }
    }

    if (expect_operand) {
        throw std::invalid_argument(tokens.empty() ? "empty expression" : "expression ends with an operator or '('");
    }
    while (!operators.empty()) {
        ExprToken token = operators.pop();
        if (token.kind == ExprToken::Kind::LeftParen) {
            detail::fail_at("unmatched '('", token.position);
        }
        emit(token.text);
    }
    return output;
}

/// Evaluates a postfix expression made of whitespace-separated numbers and the
/// operators `+ - * / ^`. Throws std::invalid_argument on malformed input and
/// std::domain_error on division by zero.
inline double evaluate_postfix(std::string_view postfix) {
    ArrayStack<double> values;
    std::size_t i = 0;
    while (i < postfix.size()) {
        if (std::isspace(static_cast<unsigned char>(postfix[i]))) {
            ++i;
            continue;
        }
        std::size_t end = i;
        while (end < postfix.size() && !std::isspace(static_cast<unsigned char>(postfix[end]))) {
            ++end;
        }
        const std::string_view token = postfix.substr(i, end - i);
        i = end;

        if (token.size() == 1 && detail::is_operator_char(token[0])) {
            if (values.size() < 2) {
                throw std::invalid_argument("operator '" + std::string(token) + "' needs two operands");
            }
            const double right = values.pop();
            const double left = values.pop();
            switch (token[0]) {
                case '+': values.push(left + right); break;
                case '-': values.push(left - right); break;
                case '*': values.push(left * right); break;
                case '/':
                    if (right == 0.0) {
                        throw std::domain_error("division by zero");
                    }
                    values.push(left / right);
                    break;
                default: values.push(std::pow(left, right)); break;
            }
        } else {
            double number = 0.0;
            const auto [ptr, ec] = std::from_chars(token.data(), token.data() + token.size(), number);
            if (ec != std::errc() || ptr != token.data() + token.size()) {
                throw std::invalid_argument("not a number: '" + std::string(token) + "'");
            }
            values.push(number);
        }
    }
    if (values.size() != 1) {
        throw std::invalid_argument(values.empty() ? "empty expression" : "malformed postfix expression");
    }
    return values.pop();
}

}  // namespace ads
