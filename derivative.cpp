#include "core.h"

namespace {

// 深拷贝表达式树
ExprTree cloneTree(const ExprNode& source)
{
    auto copy = std::make_unique<ExprNode>();

    copy->kind = source.kind;
    copy->value = source.value;
    copy->position = source.position;

    if (source.left)
        copy->left = cloneTree(*source.left);

    if (source.right)
        copy->right = cloneTree(*source.right);

    return copy;
}

}

// 表达式树递归求导
ExprTree differentiate(const ExprNode& expression)
{
    auto result = std::make_unique<ExprNode>();
    result->position = expression.position;

    switch (expression.kind)
    {
        // 常数求导
        case NodeKind::Number:
            return result;

        // 变量求导
        case NodeKind::Variable:
            result->value.numerator = 1;
            return result;

        // 检查二元运算节点
        case NodeKind::Add:
        case NodeKind::Subtract:
        case NodeKind::Multiply:
            if (!expression.left || !expression.right)
                throw CalcError(
                    "二元运算缺少操作数",
                    expression.position
                );
            break;

        // 暂未支持的运算
        default:
            throw CalcError(
                "当前仅支持常数、变量和加减乘法求导",
                expression.position
            );
    }

    const ExprNode& u = *expression.left;
    const ExprNode& v = *expression.right;

    // 加减法求导
    if (expression.kind != NodeKind::Multiply)
    {
        result->kind = expression.kind;
        result->left = differentiate(u);
        result->right = differentiate(v);

        return result;
    }

    // 乘法求导：(uv)' = u'v + uv'
    result->kind = NodeKind::Add;

    // 左子树：u'v
    result->left = std::make_unique<ExprNode>();
    result->left->kind = NodeKind::Multiply;
    result->left->left = differentiate(u);
    result->left->right = cloneTree(v);

    // 右子树：uv'
    result->right = std::make_unique<ExprNode>();
    result->right->kind = NodeKind::Multiply;
    result->right->left = cloneTree(u);
    result->right->right = differentiate(v);

    return result;
}