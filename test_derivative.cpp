#include "core.h"
#include <cassert>
#include <iostream>

int main()
{
    ExprNode number;
    number.value.numerator = 7;

    ExprTree result = differentiate(number);

    assert(result != nullptr);
    assert(result->kind == NodeKind::Number);
    assert(result->value.numerator == 0);
    assert(result->value.denominator == 1);
    assert(number.value.numerator == 7);
    assert(number.value.denominator == 1);

    ExprNode variable;
    variable.kind = NodeKind::Variable;

    ExprTree variableResult = differentiate(variable);

    assert(variableResult->kind == NodeKind::Number);
    assert(variableResult->value.numerator == 1);
    assert(variableResult->value.denominator == 1);
    assert(variable.kind == NodeKind::Variable);

    std::cout << "Constant test passed.\n";

    ExprNode negation;
    negation.kind = NodeKind::Negate;
    negation.position = 0;
    negation.left = std::make_unique<ExprNode>();
    negation.left->kind = NodeKind::Variable;

    try
    {
        differentiate(negation);
        assert(false);
    }
    catch (const CalcError &error)
    {
        std::cout << "Caught: " << error.what() << '\n';
        assert(error.position == 0);
    }

    ExprNode addition;
    addition.kind = NodeKind::Add;
    addition.left = std::make_unique<ExprNode>();
    addition.left->kind = NodeKind::Variable;
    addition.right = std::make_unique<ExprNode>();
    addition.right->value.numerator = 3;


    ExprTree addResult = differentiate(addition);
    // 先确认节点存在，才能访问节点内容
    assert(addResult != nullptr);
    assert(addResult->left != nullptr);
    assert(addResult->right != nullptr);

    // 检查新树的根节点和左节点
    assert(addResult->kind == NodeKind::Add);
    assert(addResult->left->value.numerator == 1);  
    assert(addResult->right->value.numerator == 0);
    assert(addition.left->kind == NodeKind::Variable);
    assert(addition.right->value.numerator == 3);

    ExprNode subtraction;
    subtraction.kind = NodeKind::Subtract;

    subtraction.left = std::make_unique<ExprNode>();
    subtraction.left->value.numerator = 3;

    subtraction.right = std::make_unique<ExprNode>();
    subtraction.right->kind = NodeKind::Variable;

    ExprTree subResult = differentiate(subtraction);


    assert(subResult != nullptr);
    assert(subResult->left != nullptr);
    assert(subResult->right != nullptr);

    assert(subResult->kind == NodeKind::Subtract);
    assert(subResult->left->kind == NodeKind::Number);
    assert(subResult->left->value.numerator == 0);
    assert(subResult->left->value.denominator == 1);
    assert(subResult->right->kind == NodeKind::Number);
    assert(subResult->right->value.numerator == 1);
    assert(subResult->right->value.denominator == 1);

    assert(subtraction.kind == NodeKind::Subtract);
    assert(subtraction.left->value.numerator == 3);
    assert(subtraction.right->kind == NodeKind::Variable);

    std::cout << "Addition test passed.\n";
    std::cout << "Subtraction test passed.\n";
}