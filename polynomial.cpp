#include "core.h"

// 将常数、变量及加减法表达式树转换为规范多项式。
Polynomial toPolynomial(const ExprNode& expression)
{
    switch (expression.kind)
    {
    case NodeKind::Number:
    {
        Polynomial result;
        if (expression.value.numerator == 0)
        {
            return result;
        }
        Term term;
        term.coefficient = makeRational(expression.value.numerator,
                                        expression.value.denominator);
        term.exponent = 0;
        result.push_back(term);
        return result;
    }

    case NodeKind::Variable:
    {
        Polynomial result;
        Term term;
        term.coefficient = makeRational(1);
        term.exponent = 1;
        result.push_back(term);
        return result;
    }

    case NodeKind::Add:
    case NodeKind::Subtract:
    {
        if (!expression.left || !expression.right)
        {
            throw CalcError("加减法节点缺少子节点", expression.position);
        }

        // 先递归处理左右子树，再根据当前节点完成运算。
        Polynomial left = toPolynomial(*expression.left);
        Polynomial right = toPolynomial(*expression.right);
        if (expression.kind == NodeKind::Add)
        {
            return add(left, right);
        }
        return subtract(left, right);
    }

    default:
        throw CalcError("第二轮暂时只支持常数、变量、加法和减法",
                        expression.position);
    }
}

// 两个顺序表均按指数降序排列，用两个下标进行归并。
Polynomial add(const Polynomial& a, const Polynomial& b)
{
    Polynomial result;
    std::size_t i = 0;
    std::size_t j = 0;

    while (i < a.size() && j < b.size())
    {
        if (a[i].exponent > b[j].exponent)
        {
            result.push_back(a[i]);
            ++i;
        }
        else if (a[i].exponent < b[j].exponent)
        {
            result.push_back(b[j]);
            ++j;
        }
        else
        {
            // 指数相同时调用 D 的分数加法；零系数项不存入结果。
            Rational coefficient = addRational(a[i].coefficient,
                                               b[j].coefficient);
            if (coefficient.numerator != 0)
            {
                Term term;
                term.coefficient = coefficient;
                term.exponent = a[i].exponent;
                result.push_back(term);
            }
            ++i;
            ++j;
        }
    }

    // 其中一个表已经处理完，依次追加另一个表的剩余项。
    while (i < a.size())
    {
        result.push_back(a[i]);
        ++i;
    }
    while (j < b.size())
    {
        result.push_back(b[j]);
        ++j;
    }
    return result;
}

Polynomial subtract(const Polynomial& a, const Polynomial& b)
{
    // 与加法一样归并两张有序表；同指数项直接相减。
    // 不先对整个 b 取负，以避免最小 long long 取负溢出。
    Polynomial result;
    std::size_t i = 0;
    std::size_t j = 0;
    const Rational zero = makeRational(0);

    while (i < a.size() && j < b.size())
    {
        if (a[i].exponent > b[j].exponent)
        {
            result.push_back(a[i]);
            ++i;
        }
        else if (a[i].exponent < b[j].exponent)
        {
            Term term;
            term.coefficient = subtractRational(zero, b[j].coefficient);
            term.exponent = b[j].exponent;
            result.push_back(term);
            ++j;
        }
        else
        {
            Term term;
            term.coefficient = subtractRational(a[i].coefficient,
                                                b[j].coefficient);
            term.exponent = a[i].exponent;
            if (term.coefficient.numerator != 0)
            {
                result.push_back(term);
            }
            ++i;
            ++j;
        }
    }

    while (i < a.size())
    {
        result.push_back(a[i]);
        ++i;
    }
    while (j < b.size())
    {
        Term term;
        term.coefficient = subtractRational(zero, b[j].coefficient);
        term.exponent = b[j].exponent;
        result.push_back(term);
        ++j;
    }
    return result;
}

// 输入须符合 core.h 的规范约定：分数已约分，项按指数严格降序。
std::string formatPolynomial(const Polynomial& polynomial)
{
    std::string result;
    for (std::size_t i = 0; i < polynomial.size(); ++i)
    {
        const Term& term = polynomial[i];
        const Rational& coefficient = term.coefficient;
        if (coefficient.numerator == 0)
        {
            continue;
        }

        const bool negative = coefficient.numerator < 0;
        if (negative)
        {
            result += "-";
        }
        else if (!result.empty())
        {
            result += "+";
        }

        // 先转字符串再去负号，避免对最小 long long 直接取绝对值。
        std::string numerator = std::to_string(coefficient.numerator);
        if (negative)
        {
            numerator.erase(0, 1);
        }

        // 只有非常数项的系数为 +/-1 时，省略数字 1。
        const bool omitOne = term.exponent != 0 &&
                             coefficient.denominator == 1 && numerator == "1";
        if (!omitOne)
        {
            result += numerator;
            if (coefficient.denominator != 1)
            {
                result += "/";
                result += std::to_string(coefficient.denominator);
            }
        }

        if (term.exponent != 0)
        {
            result += "x";
            if (term.exponent != 1)
            {
                result += "^";
                result += std::to_string(term.exponent);
            }
        }
    }
    return result.empty() ? "0" : result;
}
