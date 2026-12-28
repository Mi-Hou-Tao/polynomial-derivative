#include "core.h"
#include <cassert>
#include <iostream>
#include <utility>

using K = NodeKind;

// 创建测试节点
ExprTree make(K kind,
              ExprTree left = nullptr,
              ExprTree right = nullptr)
{
    auto p = std::make_unique<ExprNode>();

    p->kind = kind;
    p->left = std::move(left);
    p->right = std::move(right);
    p->position = 5;

    return p;
}

// 创建数字节点
ExprTree num(long long n)
{
    auto p = make(K::Number);
    p->value.numerator = n;

    return p;
}

// 创建变量节点
ExprTree x()
{
    return make(K::Variable);
}

// 检查数字节点
void check(const ExprTree& p, long long n)
{
    assert(p && p->kind == K::Number);
    assert(p->value.numerator == n);
    assert(p->value.denominator == 1);
}

// 检查异常
void rejects(const ExprTree& p)
{
    try
    {
        differentiate(*p);
        assert(false);
    }
    catch (const CalcError& error)
    {
        assert(error.position == 5);
    }
}

int main()
{
    // 1. 常数求导
    auto c = num(7);

    check(differentiate(*c), 0);
    check(c, 7);

    // 2. 变量求导
    check(differentiate(*x()), 1);

    // 3. 加法求导：x+3
    auto sum = differentiate(
        *make(K::Add, x(), num(3))
    );

    assert(sum && sum->kind == K::Add);
    check(sum->left, 1);
    check(sum->right, 0);

    // 4. 减法求导：3-x
    auto diff = differentiate(
        *make(K::Subtract, num(3), x())
    );

    assert(diff && diff->kind == K::Subtract);
    check(diff->left, 0);
    check(diff->right, 1);

    // 5. 乘法求导：x*(x+3)
    auto product = make(
        K::Multiply,
        x(),
        make(K::Add, x(), num(3))
    );

    auto d = differentiate(*product);

    assert(d && d->kind == K::Add);

    assert(d->left &&
           d->left->kind == K::Multiply);

    assert(d->right &&
           d->right->kind == K::Multiply);

    check(d->left->left, 1);

    auto& copy = d->left->right;

    assert(copy && copy->kind == K::Add);

    assert(copy->left &&
           copy->left->kind == K::Variable);

    check(copy->right, 3);

    assert(d->right->left &&
           d->right->left->kind == K::Variable);

    assert(d->right->left.get() != product->left.get());

    assert(d->right->right &&
           d->right->right->kind == K::Add);

    check(d->right->right->left, 1);
    check(d->right->right->right, 0);

    // 6. 深拷贝测试
    copy->right->value.numerator = 99;

    check(product->right->right, 3);

    // 7. 一元负号求导：-x
    auto neg = differentiate(
        *make(K::Negate, x())
    );

    assert(neg && neg->kind == K::Negate);
    assert(!neg->right);

    check(neg->left, 1);

    // 8. 零次幂求导：x^0
    check(
        differentiate(*make(K::Power, x(), num(0))),
        0
    );

    // 9. 一次幂求导：x^1
    check(
        differentiate(*make(K::Power, x(), num(1))),
        1
    );

    // 10. 复合幂运算求导：(2x)^3
    auto base = make(K::Multiply, num(2), x());

    auto original = make(
        K::Power,
        std::move(base),
        num(3)
    );

    auto result = differentiate(*original);

    assert(result && result->kind == K::Multiply);

    auto& factor = result->left;

    assert(factor && factor->kind == K::Multiply);

    check(factor->left, 3);

    auto& power = factor->right;

    assert(power && power->kind == K::Power);

    check(power->right, 2);

    assert(power->left &&
           power->left->kind == K::Multiply);

    assert(power->left.get() != original->left.get());

    check(power->left->left, 2);

    // 原树指数仍然为3
    check(original->right, 3);

    // 检查内部函数的导数
    auto& inner = result->right;

    assert(inner && inner->kind == K::Add);

    assert(inner->right &&
           inner->right->kind == K::Multiply);

    check(inner->right->left, 2);
    check(inner->right->right, 1);

    // 11. 异常测试

    // 缺少操作数
    rejects(make(K::Negate));

    // 负指数
    rejects(make(K::Power, x(), num(-2)));

    // 变量指数
    rejects(make(K::Power, x(), x()));

    // 暂未支持的除法
    rejects(make(K::Divide, x(), num(2)));

    std::cout << "All derivative tests passed.\n";

    return 0;
}