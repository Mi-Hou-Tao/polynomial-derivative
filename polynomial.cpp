#include "core.h"

// 常数节点转为多项式。
// 第一阶段只处理 Number，
Polynomial toPolynomial(const ExprNode& expression)
{
    if (expression.kind != NodeKind::Number)
    {
        throw CalcError(
            "第一阶段暂时只支持常数节点",
            expression.position
        );
    }

    // 初始化空顺序表
    Polynomial result;

    // 零多项式用空表表示。
    if (expression.value.numerator == 0)
    {
        return result;
    }

    // 常数 c 指数为 0。
    Term term;
    term.coefficient = expression.value;
    term.exponent = 0;

    // 表尾插入
    result.push_back(term);

    return result;
}

// 将常数多项式转换为字符串。
std::string formatPolynomial(const Polynomial& polynomial)
{
    // 判空
    if (polynomial.empty())
    {
        return "0";
    }

    // 第一阶段只支持一个指数为 0 的常数项。
    if (polynomial.size() != 1 || polynomial[0].exponent != 0)
    {
        throw CalcError("第一阶段暂时只支持常数多项式输出");
    }

    // 读取第一项
    const Term& term = polynomial[0];
    const Rational& coefficient = term.coefficient;

    std::string result = std::to_string(coefficient.numerator);

    // 分母为 1 时只输出整数，否则输出分数。
    if (coefficient.denominator != 1)
    {
        result += "/";
        result += std::to_string(coefficient.denominator);
    }

    return result;
}