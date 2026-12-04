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
}