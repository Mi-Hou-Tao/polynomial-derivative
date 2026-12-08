// 岗位 A：parseExpression —— 把输入字符串解析成表达式树。
//
// 语法（见 core.h 的约定）：
//   表达式 := 加减
//   加减   := 乘除 (('+' | '-') 乘除)*          // 左结合，优先级最低
//   乘除   := 一元 (('*' | '/') 一元)*          // 左结合；另含“常数紧跟 x”的省略乘号
//   一元   := ('+' | '-')* 乘方                 // 一元正负号
//   乘方   := 基本 ('^' 非负整数)?              // 优先级最高（除括号）
//   基本   := 'x' | '(' 表达式 ')' | 数字
//
// 优先级：括号 > 乘方 > 一元正负号 > 乘除 > 加减。
// -x^2 解释为 -(x^2)；--x 解释为 -(-x)；x*-x 合法。
//
// 约束（解析期检查）：
//   * 幂的指数必须是非负整数（不支持 x^-1 等）。
//   * 除号右侧必须是（可带一元负号的）非零常数（不支持 x/(x+1)、x/0）。
//   * 数字不带正负号，正负由 Negate 节点表达；数字范围限制在 long long 内。
//   * 仅“常数后面紧跟 x”可省略乘号（6x、-3x^2、2*3x、x*2x）；其余位置乘号不可省略。

#include "core.h"

#include <cctype>
#include <climits>
#include <utility>

namespace {

// 判断节点是否为“纯数值常量”：Number，或被若干层 Negate 包裹的 Number。
// 用于识别省略乘号（6x），以及“除号右侧必须是常数”的约束。
bool isNumericConstant(const ExprNode* n) {
    if (n == nullptr) return false;
    if (n->kind == NodeKind::Number) return true;
    if (n->kind == NodeKind::Negate) return isNumericConstant(n->left.get());
    return false;
}

// 判断节点“最右侧因子”是否为纯数值常量。
// 乘除左结合，lhs 最右侧的因子正是紧挨着后面 x 的那一项；
// 它必须是常数才允许省略乘号，于是 2*3x、x*2x 也能正确解析。
bool rightmostIsNumericConstant(const ExprNode* n) {
    if (n == nullptr) return false;
    if (n->kind == NodeKind::Number) return true;
    if (n->kind == NodeKind::Negate) return rightmostIsNumericConstant(n->left.get());
    if (n->kind == NodeKind::Multiply) return rightmostIsNumericConstant(n->right.get());
    return false;
}

// 若节点是纯数值常量，则求其整数值（Number 的 value 为 n/1，Negate 取负），
// 成功返回 true；否则返回 false。
bool constantIntegerValue(const ExprNode* n, long long& out) {
    if (n->kind == NodeKind::Number) {
        out = n->value.numerator;  // 分母恒为 1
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

    // ---- 节点构造 ----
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

    // 加减 := 乘除 (('+' | '-') 乘除)*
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

    // 乘除 := 一元 (('*' | '/') 一元 | 省略乘号)*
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
                // 除号右侧必须是（可带一元负号的）非零常数。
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
                // 省略乘号：常数后面紧跟 x，如 6x、-3x^2、2*3x、x*2x。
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

    // 一元 := ('+' | '-')* 乘方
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

    // 乘方 := 基本 ('^' 非负整数)?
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

    // 基本 := 'x' | '(' 表达式 ')' | 数字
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
            return inner;  // 括号仅用于分组，直接返回内部树
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            return parseNumber();
        }
        if (c == '\0') {
            throw CalcError("表达式意外结束", pos_);
        }
        throw CalcError(std::string("无法识别的字符 '") + c + "'", pos_);
    }

    // 数字 := [0-9]+（不带符号；正负由 Negate 表达），值限制在 long long 内。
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
