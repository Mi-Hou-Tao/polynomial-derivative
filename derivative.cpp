#include "core.h"
#include <utility>

namespace {

using K = NodeKind;

// 创建表达式树节点
ExprTree node(K kind, std::size_t pos,
              ExprTree left = nullptr,
              ExprTree right = nullptr)
{
    auto p = std::make_unique<ExprNode>();

    p->kind = kind;
    p->position = pos;
    p->left = std::move(left);
    p->right = std::move(right);

    return p;
}

// 创建数字节点
ExprTree number(long long n, std::size_t pos)
{
    auto p = node(K::Number, pos);
    p->value = Rational{n, 1};

    return p;
}

// 深拷贝表达式树
ExprTree cloneTree(const ExprNode& e)
{
    auto p = node(e.kind, e.position);

    p->value = e.value;

    if (e.left)
        p->left = cloneTree(*e.left);

    if (e.right)
        p->right = cloneTree(*e.right);

    return p;
}

}

// 表达式树递归求导
ExprTree differentiate(const ExprNode& e)
{
    const auto pos = e.position;

    switch (e.kind)
    {
        // 常数求导
        case K::Number:
            return number(0, pos);

        // 变量求导
        case K::Variable:
            return number(1, pos);

        // 一元负号求导
        case K::Negate:
            if (!e.left || e.right)
                throw CalcError("Invalid unary minus", pos);

            return node(
                K::Negate,
                pos,
                differentiate(*e.left)
            );

        // 除法留到第五轮
        case K::Divide:
            throw CalcError(
                "Division is not supported yet",
                pos
            );

        default:
            break;
    }

    // 检查二元运算节点
    if (!e.left || !e.right)
        throw CalcError("Missing operand", pos);

    const auto& u = *e.left;
    const auto& v = *e.right;

    switch (e.kind)
    {
        // 加减法求导
        case K::Add:
        case K::Subtract:
            return node(
                e.kind,
                pos,
                differentiate(u),
                differentiate(v)
            );

        // 乘法求导
        // (uv)' = u'v + uv'
        case K::Multiply:
        {
            auto a = node(
                K::Multiply,
                pos,
                differentiate(u),
                cloneTree(v)
            );

            auto b = node(
                K::Multiply,
                pos,
                cloneTree(u),
                differentiate(v)
            );

            return node(
                K::Add,
                pos,
                std::move(a),
                std::move(b)
            );
        }

        // 幂运算求导
        // (u^n)' = n*u^(n-1)*u'
        case K::Power:
        {
            // 指数必须是非负整数
            if (v.kind != K::Number ||
                v.value.denominator != 1 ||
                v.value.numerator < 0 ||
                v.left || v.right)
            {
                throw CalcError(
                    "Expected a nonnegative integer exponent",
                    v.position
                );
            }

            const long long n = v.value.numerator;

            // u^0 = 1，导数为0
            if (n == 0)
                return number(0, pos);

            // u^1 = u，直接对u求导
            if (n == 1)
                return differentiate(u);

            // 构造 u^(n-1)
            auto power = node(
                K::Power,
                pos,
                cloneTree(u),
                number(n - 1, v.position)
            );

            // 构造 n*u^(n-1)
            auto factor = node(
                K::Multiply,
                pos,
                number(n, v.position),
                std::move(power)
            );

            // 构造 n*u^(n-1)*u'
            return node(
                K::Multiply,
                pos,
                std::move(factor),
                differentiate(u)
            );
        }

        default:
            throw CalcError("Unknown node kind", pos);
    }
}