// 岗位 C 独立测试：只需与 polynomial.cpp、D-rational.cpp 一起编译。
#include "core.h"
#include <climits>
#include <iostream>
#include <utility>

namespace
{
// 先检查顺序表，再对照预期的输出。仅看字符串会漏掉表中的零系数项。
void check(const std::string& name, const Polynomial& result,
           const std::string& expected)
{
    for (std::size_t i = 0; i < result.size(); ++i)
    {
        const Term& term = result[i];
        if (term.exponent < 0 || (i > 0 && result[i - 1].exponent <= term.exponent))
        {
            throw std::runtime_error(name + "：指数不符合严格降序要求");
        }
        const Rational& c = term.coefficient;
        if (c.numerator == 0 || c.denominator <= 0 ||
            makeRational(c.numerator, c.denominator).denominator != c.denominator)
        {
            throw std::runtime_error(name + "：存在零系数项或未规范的分数");
        }
    }

    std::string actual = formatPolynomial(result);
    if (actual != expected)
    {
        throw std::runtime_error(name + " 预期 " + expected + "，实际 " + actual);
    }
    std::cout << "PASS  " << name << " -> " << actual << '\n';
}

// 手工建立表达式树，便于单独测试多项式模块。
ExprTree number(long long value, long long denominator = 1)
{
    ExprTree tree = std::make_unique<ExprNode>();
    tree->kind = NodeKind::Number;
    tree->value = makeRational(value, denominator);
    return tree;
}

ExprTree variable()
{
    ExprTree tree = std::make_unique<ExprNode>();
    tree->kind = NodeKind::Variable;
    return tree;
}

ExprTree operation(NodeKind kind, ExprTree left, ExprTree right)
{
    ExprTree tree = std::make_unique<ExprNode>();
    tree->kind = kind;
    tree->left = std::move(left);
    tree->right = std::move(right);
    return tree;
}

void testMultiply()
{
    Polynomial a = {{makeRational(1), 1}, {makeRational(1), 0}};
    Polynomial b = {{makeRational(1), 1}, {makeRational(-1), 0}};
    Polynomial zero;
    check("(x+1)*(x+1)", multiply(a, a), "x^2+2x+1");
    check("(x+1)*(x-1)", multiply(a, b), "x^2-1");
    check("0*(x+1)", multiply(zero, a), "0");
    check("(x+1)*0", multiply(a, zero), "0");

    // 指数不连续，且第一个表的项数较多。
    Polynomial p = {{makeRational(1), 3}, {makeRational(1), 1}, {makeRational(1), 0}};
    Polynomial q = {{makeRational(-1), 1}, {makeRational(1), 0}};
    check("(x^3+x+1)*(1-x)", multiply(p, q), "-x^4+x^3-x^2+1");

    // 一次项的系数为 -1/2 + 1/2，抵消后只剩二次项和常数项。
    Polynomial c = {{makeRational(1, 2), 1}, {makeRational(1, 3), 0}};
    Polynomial d = {{makeRational(3, 2), 1}, {makeRational(-1), 0}};
    check("(1/2x+1/3)*(3/2x-1)", multiply(c, d), "3/4x^2-1/3");
}

void testTree()
{
    ExprTree left = operation(NodeKind::Add, variable(), number(1));
    ExprTree right = operation(NodeKind::Subtract, variable(), number(1));
    ExprTree tree = operation(NodeKind::Multiply, std::move(left), std::move(right));
    check("tree (x+1)*(x-1)", toPolynomial(*tree), "x^2-1");

    // 整个表达式为 (x+1)*(x-1) - (x*x-1)，所有项都应抵消。
    ExprTree square = operation(NodeKind::Multiply, variable(), variable());
    ExprTree other = operation(NodeKind::Subtract, std::move(square), number(1));
    ExprTree difference = operation(NodeKind::Subtract, std::move(tree), std::move(other));
    check("(x+1)*(x-1)-(x*x-1)", toPolynomial(*difference), "0");

    // 乘积 3*x 求导后，可能收到尚未化简的导数树。
    ExprTree first = operation(NodeKind::Multiply, number(0), variable());
    ExprTree second = operation(NodeKind::Multiply, number(3), number(1));
    ExprTree sum = operation(NodeKind::Add, std::move(first), std::move(second));
    check("0*x+3*1", toPolynomial(*sum), "3");
}

void testExponentOverflow()
{
    Polynomial a = {{makeRational(1), INT_MAX}};
    Polynomial x = {{makeRational(1), 1}};
    try
    {
        multiply(a, x);
    }
    catch (const CalcError&)
    {
        std::cout << "PASS  exponent overflow\n";
        return;
    }
    throw std::runtime_error("指数溢出时应抛出 CalcError");
}

// 幂结点的右子树是指数，负号结点只有左子树。
ExprTree power(ExprTree base, long long n)
{
    return operation(NodeKind::Power, std::move(base), number(n));
}

ExprTree negative(ExprTree child)
{
    return operation(NodeKind::Negate, std::move(child), nullptr);
}

void checkTree(const std::string& name, const ExprTree& tree, const std::string& expected)
{
    check(name, toPolynomial(*tree), expected);
}

void testPower()
{
    checkTree("0^0", power(number(0), 0), "1");
    checkTree("x^0", power(variable(), 0), "1");
    checkTree("x^1", power(variable(), 1), "x");
    checkTree("(-1/2)^3", power(number(-1, 2), 3), "-1/8");
    checkTree("(-2)^63", power(number(-2), 63), std::to_string(LLONG_MIN));

    ExprTree zero = operation(NodeKind::Subtract, variable(), variable());
    checkTree("(x-x)^3", power(std::move(zero), 3), "0");

    ExprTree sum = operation(NodeKind::Add, variable(), number(1));
    checkTree("(x+1)^3", power(std::move(sum), 3), "x^3+3x^2+3x+1");
    checkTree("(-1)^LLONG_MAX", power(number(-1), LLONG_MAX), "-1");
    checkTree("x^INT_MAX", power(variable(), INT_MAX), "x^" + std::to_string(INT_MAX));
}

void testNegate()
{
    checkTree("-0", negative(number(0)), "0");
    checkTree("-(-x)", negative(negative(variable())), "x");
    checkTree("-x^2", negative(power(variable(), 2)), "-x^2");
    checkTree("(-x)^2", power(negative(variable()), 2), "x^2");

    ExprTree difference = operation(NodeKind::Subtract, variable(), number(1));
    ExprTree tree = negative(power(std::move(difference), 3));
    checkTree("-(x-1)^3", tree, "-x^3+3x^2-3x+1");

    ExprTree sum = operation(NodeKind::Add, variable(), number(1, 2));
    checkTree("-(x+1/2)^2", negative(power(std::move(sum), 2)), "-x^2-x-1/4");
}

// 直接建立除法结点，独立测试时不需要调用解析和求导模块。
ExprTree quotient(ExprTree left, ExprTree right)
{
    return operation(NodeKind::Divide, std::move(left), std::move(right));
}

void testDivide()
{
    checkTree("0/3", quotient(number(0), number(3)), "0");
    checkTree("6/4", quotient(number(6), number(4)), "3/2");
    checkTree("x/-2", quotient(variable(), negative(number(2))), "-1/2x");
    checkTree("x/(-(-2))", quotient(variable(), negative(negative(number(2)))), "1/2x");
    checkTree("x/2/3", quotient(quotient(variable(), number(2)), number(3)), "1/6x");

    // (x+1)^2 的三项都要除以 -2，系数为 -1 的一次项只写 -x。
    ExprTree sum = operation(NodeKind::Add, variable(), number(1));
    ExprTree tree = quotient(power(std::move(sum), 2), negative(number(2)));
    checkTree("(x+1)^2/(-2)", tree, "-1/2x^2-x-1/2");

    // x^2/3 求导后，交给多项式模块的表达式可写成 (2*x)/3。
    ExprTree twice = operation(NodeKind::Multiply, number(2), variable());
    checkTree("(2*x)/3", quotient(std::move(twice), number(3)), "2/3x");

    ExprTree a = quotient(variable(), number(2));
    ExprTree b = quotient(variable(), number(3));
    ExprTree total = operation(NodeKind::Add, std::move(a), std::move(b));
    checkTree("x/2+x/3", total, "5/6x");
    ExprTree fiveX = operation(NodeKind::Multiply, number(5), variable());
    ExprTree c = quotient(std::move(fiveX), number(-6));
    tree = operation(NodeKind::Add, std::move(total), std::move(c));
    checkTree("x/2+x/3+5x/(-6)", tree, "0");

    // 手工构造分数常量结点，验证除法的约分和符号处理。
    checkTree("(-2/3)/(4/9)", quotient(number(-2, 3), number(4, 9)), "-3/2");
    checkTree("min/min", quotient(number(LLONG_MIN), number(LLONG_MIN)), "1");
}

void checkError(const std::string& name, ExprTree tree)
{
    tree->position = 4;
    try
    {
        toPolynomial(*tree);
    }
    catch (const CalcError& error)
    {
        if (error.position != tree->position)
        {
            throw std::runtime_error(name + " 的报错位置不正确");
        }
        std::cout << "PASS  " << name << '\n';
        return;
    }
    throw std::runtime_error(name + " 应抛出 CalcError");
}

void testInvalidTree()
{
    checkError("missing operand", negative(nullptr));
    checkError("extra operand", operation(NodeKind::Negate, variable(), number(1)));
    checkError("missing base", power(nullptr, 0));
    checkError("missing exponent", operation(NodeKind::Power, variable(), nullptr));
    checkError("x^-1", power(variable(), -1));
    checkError("x^x", operation(NodeKind::Power, variable(), variable()));
    checkError("x^(1/2)", operation(NodeKind::Power, variable(), number(1, 2)));
    checkError("degree overflow", power(power(variable(), 2), INT_MAX));

    checkError("missing dividend", quotient(nullptr, number(2)));
    checkError("missing divisor", quotient(variable(), nullptr));
    checkError("0/0", quotient(number(0), number(0)));
    checkError("x/-0", quotient(variable(), negative(number(0))));
    checkError("x/x", quotient(variable(), variable()));
    checkError("x/(-x)", quotient(variable(), negative(variable())));
    checkError("invalid minus", quotient(variable(), negative(nullptr)));
    ExprTree sum = operation(NodeKind::Add, number(1), number(2));
    checkError("x/(1+2)", quotient(variable(), std::move(sum)));
    checkError("min/(-1)", quotient(number(LLONG_MIN), number(-1)));
}
}

int main()
{
    try
    {
        testMultiply();
        testTree();
        testExponentOverflow();
        testPower();
        testNegate();
        testDivide();
        testInvalidTree();
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL  " << error.what() << '\n';
        return 1;
    }
    return 0;
}
