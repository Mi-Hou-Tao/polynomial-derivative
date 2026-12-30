#include "core.h"
#include <climits>

namespace
{
// 求多项式 p 的 n 次幂，调用时 n 为正整数。
Polynomial positivePower(const Polynomial& p, long long n)
{
    if (n == 1 || p.empty())
    {
        return p;
    }

    // 设 k = n / 2，只递归求一次 p 的 k 次幂。
    // n 为偶数时，p^(2k) = p^k * p^k。n 为奇数时，再乘一个 p。
    Polynomial half = positivePower(p, n / 2);
    Polynomial result = multiply(half, half);
    if (n % 2 == 1)
    {
        result = multiply(result, p);
    }
    return result;
}

// 除号右边只能是常数，常数外面可以有一元负号。
// 直接检查右子树的结构，避免把 1+2 这样的表达式当成常数结点。
Rational readDivisor(const ExprNode& node)
{
    if (node.kind == NodeKind::Number && !node.left && !node.right)
    {
        return makeRational(node.value.numerator, node.value.denominator);
    }
    if (node.kind == NodeKind::Negate && node.left && !node.right)
    {
        Rational value = readDivisor(*node.left);
        return subtractRational(makeRational(0), value);
    }
    throw CalcError("除号右侧必须是常数", node.position);
}
}

// 按后序遍历的次序处理表达式树，先处理子树，再处理根结点。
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
    case NodeKind::Multiply:
    {
        if (!expression.left || !expression.right)
        {
            throw CalcError("二元运算结点缺少子结点", expression.position);
        }

        Polynomial left = toPolynomial(*expression.left);
        Polynomial right = toPolynomial(*expression.right);
        if (expression.kind == NodeKind::Add)
        {
            return add(left, right);
        }
        if (expression.kind == NodeKind::Subtract)
        {
            return subtract(left, right);
        }
        return multiply(left, right);
    }

    case NodeKind::Divide:
    {
        if (!expression.left || !expression.right)
        {
            throw CalcError("除法结点缺少被除数或除数", expression.position);
        }

        Polynomial result = toPolynomial(*expression.left);
        try
        {
            // 零多项式用空表表示，遍历前也必须检查除数。
            const Rational divisor = readDivisor(*expression.right);
            if (divisor.numerator == 0)
            {
                throw CalcError("除数不能为 0", expression.right->position);
            }

            // 顺序访问各项，只改变系数。指数及原有的降序排列保持不变。
            for (std::size_t i = 0; i < result.size(); ++i)
            {
                Term& term = result[i];
                term.coefficient = divideRational(term.coefficient, divisor);
            }
        }
        catch (CalcError& error)
        {
            // 分数运算不含输入位置，出错时补上除号的位置。
            if (error.position == CalcError::noPosition)
            {
                error.position = expression.position;
            }
            throw;
        }
        return result;
    }

    case NodeKind::Negate:
    {
        if (!expression.left || expression.right)
        {
            throw CalcError("一元负号结点应当只有左子树", expression.position);
        }

        // 空顺序表表示零多项式，利用 -p = 0 - p 对各项取反。
        Polynomial zero;
        Polynomial p = toPolynomial(*expression.left);
        return subtract(zero, p);
    }

    case NodeKind::Power:
    {
        if (!expression.left || !expression.right)
        {
            throw CalcError("幂运算结点缺少底数或指数", expression.position);
        }

        // 右子树必须是表示非负整数的叶结点。
        const ExprNode& exponent = *expression.right;
        if (exponent.kind != NodeKind::Number || exponent.left || exponent.right ||
            exponent.value.denominator != 1 || exponent.value.numerator < 0)
        {
            throw CalcError("指数必须是非负整数", expression.position);
        }

        const long long n = exponent.value.numerator;
        if (n == 0)
        {
            // 按 core.h 的约定，零次幂恒为 1，包括 0^0。
            Polynomial one;
            one.push_back({makeRational(1), 0});
            return one;
        }

        Polynomial base = toPolynomial(*expression.left);
        // 首项指数为最高次数。先用除法判断次数乘以 n 是否越界。
        if (!base.empty() && base[0].exponent > INT_MAX / n)
        {
            throw CalcError("多项式的指数超出 int 范围", expression.position);
        }
        return positivePower(base, n);
    }

    default:
        throw CalcError("当前不支持此运算结点", expression.position);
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

// 多项式相乘
Polynomial multiply(const Polynomial& a, const Polynomial& b)
{
    Polynomial result;
    if (a.empty() || b.empty())
    {
        return result;
    }

    // 两表均按指数降序排列，只需检查两个最高次项的指数之和。
    if (a[0].exponent > INT_MAX - b[0].exponent)
    {
        throw CalcError("多项式的指数超出 int 范围");
    }

    // 取项数较少的表作外循环，减少归并次数。
    if (a.size() > b.size())
    {
        return multiply(b, a);
    }

    Polynomial partial;
    partial.reserve(b.size());
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        partial.clear();
        for (std::size_t j = 0; j < b.size(); ++j)
        {
            // 单项式相乘，系数相乘，指数相加。
            Term term;
            term.coefficient = multiplyRational(a[i].coefficient, b[j].coefficient);
            term.exponent = a[i].exponent + b[j].exponent;
            partial.push_back(term);
        }

        // 各项指数都加上同一个数，仍为降序。归并时合并同类项，略去零系数项。
        result = add(result, partial);
    }
    return result;
}

// 输入符合 core.h 的规范约定：分数已约分，项按指数严格降序。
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
