#include "core.h"

#include <cctype>
#include <climits>
#include <utility>

namespace {

bool isNumericConstant(const ExprNode* n) {
    if (n == nullptr) return false;
    if (n->kind == NodeKind::Number) return true;
    if (n->kind == NodeKind::Negate) return isNumericConstant(n->left.get());
    return false;
}

// 乘除左结合：最右侧因子是常数才允许省略乘号（2*3x、x*2x）。
bool rightmostIsNumericConstant(const ExprNode* n) {
    if (n == nullptr) return false;
    if (n->kind == NodeKind::Number) return true;
    if (n->kind == NodeKind::Negate) return rightmostIsNumericConstant(n->left.get());
    if (n->kind == NodeKind::Multiply) return rightmostIsNumericConstant(n->right.get());
    return false;
}

bool constantIntegerValue(const ExprNode* n, long long& out) {
    if (n->kind == NodeKind::Number) {
        out = n->value.numerator;
        return true;
    }
    if (n->kind == NodeKind::Negate) {
        long long inner = 0;
        if (constantIntegerValue(n->left.get(), inner)) {
            out = -inner;
            return true;
        }
    }
    return false;
}

class Parser {
public:
    explicit Parser(const std::string& input) : input_(input), pos_(0) {}

    ExprTree run() {
        if (input_.empty()) {
            throw CalcError("输入为空");
        }
        ExprTree tree = parseAddSub();
        if (pos_ != input_.size()) {
            throw CalcError(std::string("无法识别的字符 '") + input_[pos_] + "'",
                            pos_);
        }
        return tree;
    }

private:
    const std::string& input_;
    std::size_t pos_;

    char peek() const { return pos_ < input_.size() ? input_[pos_] : '\0'; }
    void advance() { ++pos_; }

    static ExprTree makeNode(NodeKind kind, std::size_t pos) {
        ExprTree n(new ExprNode());
        n->kind = kind;
        n->position = pos;
        return n;
    }

    static ExprTree makeBinary(NodeKind kind, ExprTree lhs, ExprTree rhs,
                               std::size_t pos) {
        ExprTree n = makeNode(kind, pos);
        n->left = std::move(lhs);
        n->right = std::move(rhs);
        return n;
    }

    static ExprTree makeNegate(ExprTree child, std::size_t pos) {
        ExprTree n = makeNode(NodeKind::Negate, pos);
        n->left = std::move(child);
        return n;
    }

    ExprTree parseAddSub() {
        ExprTree lhs = parseMulDiv();
        while (true) {
            char c = peek();
            if (c == '+') {
                std::size_t p = pos_;
                advance();
                ExprTree rhs = parseMulDiv();
                lhs = makeBinary(NodeKind::Add, std::move(lhs), std::move(rhs), p);
            } else if (c == '-') {
                std::size_t p = pos_;
                advance();
                ExprTree rhs = parseMulDiv();
                lhs = makeBinary(NodeKind::Subtract, std::move(lhs), std::move(rhs), p);
            } else {
                break;
            }
        }
        return lhs;
    }

    ExprTree parseMulDiv() {
        ExprTree lhs = parseUnary();
        while (true) {
            char c = peek();
            if (c == '*') {
                std::size_t p = pos_;
                advance();
                ExprTree rhs = parseUnary();
                lhs = makeBinary(NodeKind::Multiply, std::move(lhs), std::move(rhs), p);
            } else if (c == '/') {
                std::size_t p = pos_;
                advance();
                ExprTree rhs = parseUnary();
                if (!isNumericConstant(rhs.get())) {
                    std::size_t ep =
                        rhs->position != CalcError::noPosition ? rhs->position : p;
                    throw CalcError("除号右侧必须是常数", ep);
                }
                long long v = 0;
                constantIntegerValue(rhs.get(), v);
                if (v == 0) {
                    std::size_t ep =
                        rhs->position != CalcError::noPosition ? rhs->position : p;
                    throw CalcError("除数不能为 0", ep);
                }
                lhs = makeBinary(NodeKind::Divide, std::move(lhs), std::move(rhs), p);
            } else if (c == 'x' && rightmostIsNumericConstant(lhs.get())) {
                std::size_t p =
                    lhs->position != CalcError::noPosition ? lhs->position : pos_;
                ExprTree rhs = parseUnary();
                lhs = makeBinary(NodeKind::Multiply, std::move(lhs), std::move(rhs), p);
            } else {
                break;
            }
        }
        return lhs;
    }

    ExprTree parseUnary() {
        bool negative = false;
        std::size_t p = pos_;
        while (true) {
            char c = peek();
            if (c == '-') {
                negative = !negative;
                advance();
            } else if (c == '+') {
                advance();
            } else {
                break;
            }
        }
        ExprTree child = parsePower();
        if (negative) {
            return makeNegate(std::move(child), p);
        }
        return child;
    }

    ExprTree parsePower() {
        ExprTree base = parsePrimary();
        if (peek() == '^') {
            std::size_t p = pos_;
            advance();
            if (!std::isdigit(static_cast<unsigned char>(peek()))) {
                throw CalcError("指数必须是非负整数", pos_);
            }
            ExprTree exponent = parseNumber();
            base = makeBinary(NodeKind::Power, std::move(base), std::move(exponent), p);
        }
        return base;
    }

    ExprTree parsePrimary() {
        char c = peek();
        if (c == 'x') {
            std::size_t p = pos_;
            advance();
            return makeNode(NodeKind::Variable, p);
        }
        if (c == '(') {
            advance();
            ExprTree inner = parseAddSub();
            if (peek() != ')') {
                throw CalcError("缺少右括号 ')'", pos_);
            }
            advance();
            return inner;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            return parseNumber();
        }
        if (c == '\0') {
            throw CalcError("表达式意外结束", pos_);
        }
        throw CalcError(std::string("无法识别的字符 '") + c + "'", pos_);
    }

    ExprTree parseNumber() {
        std::size_t p = pos_;
        unsigned long long value = 0;
        bool any = false;
        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            any = true;
            unsigned long long d = static_cast<unsigned long long>(peek() - '0');
            const unsigned long long kMax =
                static_cast<unsigned long long>(LLONG_MAX);
            if (value > (kMax - d) / 10ULL) {
                throw CalcError("数字超出 long long 范围", p);
            }
            value = value * 10ULL + d;
            advance();
        }
        if (!any) {
            throw CalcError("期望一个数字", pos_);
        }
        ExprTree n = makeNode(NodeKind::Number, p);
        n->value = Rational{static_cast<long long>(value), 1};
        return n;
    }
};

}  // namespace

ExprTree parseExpression(const std::string& input) {
    Parser parser(input);
    return parser.run();
}
