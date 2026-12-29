#include "core.h"

#include <cassert>
#include <iostream>

namespace {

bool isNumber(const ExprNode* n, long long v) {
    return n != nullptr && n->kind == NodeKind::Number &&
           n->value.numerator == v && n->value.denominator == 1;
}

bool isVariable(const ExprNode* n) {
    return n != nullptr && n->kind == NodeKind::Variable;
}

bool isPower(const ExprNode* n) {
    return n != nullptr && n->kind == NodeKind::Power;
}

bool isNegate(const ExprNode* n) {
    return n != nullptr && n->kind == NodeKind::Negate;
}

bool isDivide(const ExprNode* n) {
    return n != nullptr && n->kind == NodeKind::Divide;
}

ExprTree parseOrDie(const std::string& input) {
    ExprTree tree = parseExpression(input);
    assert(tree != nullptr);
    return tree;
}

void test6x() {
    ExprTree t = parseOrDie("6x");
    assert(t->kind == NodeKind::Multiply);
    assert(isNumber(t->left.get(), 6));
    assert(isVariable(t->right.get()));
    std::cout << "6x passed\n";
}

void test2Times3x() {
    ExprTree t = parseOrDie("2*3x");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left != nullptr && t->left->kind == NodeKind::Multiply);
    assert(isNumber(t->left->left.get(), 2));
    assert(isNumber(t->left->right.get(), 3));
    assert(isVariable(t->right.get()));
    std::cout << "2*3x passed\n";
}

void testXTimes2x() {
    ExprTree t = parseOrDie("x*2x");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left != nullptr && t->left->kind == NodeKind::Multiply);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 2));
    assert(isVariable(t->right.get()));
    std::cout << "x*2x passed\n";
}

void test2TimesNeg3x() {
    ExprTree t = parseOrDie("2*-3x");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left != nullptr && t->left->kind == NodeKind::Multiply);
    assert(isNumber(t->left->left.get(), 2));
    assert(t->left->right != nullptr && t->left->right->kind == NodeKind::Negate);
    assert(isNumber(t->left->right->left.get(), 3));
    assert(isVariable(t->right.get()));
    std::cout << "2*-3x passed\n";
}

void testChainedImplicit() {
    ExprTree t = parseOrDie("3x*2x");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left != nullptr && t->left->kind == NodeKind::Multiply);
    assert(t->left->left != nullptr && t->left->left->kind == NodeKind::Multiply);
    assert(isNumber(t->left->left->left.get(), 3));
    assert(isVariable(t->left->left->right.get()));
    assert(isNumber(t->left->right.get(), 2));
    assert(isVariable(t->right.get()));
    std::cout << "3x*2x passed\n";
}

void testNeg3x2() {
    ExprTree t = parseOrDie("-3x^2");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left != nullptr && t->left->kind == NodeKind::Negate);
    assert(isNumber(t->left->left.get(), 3));
    assert(t->right != nullptr && t->right->kind == NodeKind::Power);
    assert(isVariable(t->right->left.get()));
    assert(isNumber(t->right->right.get(), 2));
    std::cout << "-3x^2 passed\n";
}

void testPrecedenceAddMul() {
    ExprTree t = parseOrDie("x+x*x");
    assert(t->kind == NodeKind::Add);
    assert(isVariable(t->left.get()));
    assert(t->right != nullptr && t->right->kind == NodeKind::Multiply);
    assert(isVariable(t->right->left.get()));
    assert(isVariable(t->right->right.get()));
    std::cout << "x+x*x passed\n";
}

void testParenExplicitRight() {
    ExprTree t = parseOrDie("x*(x+1)");
    assert(t->kind == NodeKind::Multiply);
    assert(isVariable(t->left.get()));
    assert(t->right != nullptr && t->right->kind == NodeKind::Add);
    assert(isVariable(t->right->left.get()));
    assert(isNumber(t->right->right.get(), 1));
    std::cout << "x*(x+1) passed\n";
}

void testParenExplicitLeft() {
    ExprTree t = parseOrDie("(x+1)*x");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left != nullptr && t->left->kind == NodeKind::Add);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 1));
    assert(isVariable(t->right.get()));
    std::cout << "(x+1)*x passed\n";
}

void testLeftAssocSubtract() {
    ExprTree t = parseOrDie("x-x-x");
    assert(t->kind == NodeKind::Subtract);
    assert(t->left != nullptr && t->left->kind == NodeKind::Subtract);
    assert(isVariable(t->left->left.get()));
    assert(isVariable(t->left->right.get()));
    assert(isVariable(t->right.get()));
    std::cout << "x-x-x passed\n";
}

void testLeftAssocDivide() {
    ExprTree t = parseOrDie("x/2/3");
    assert(t->kind == NodeKind::Divide);
    assert(t->left != nullptr && t->left->kind == NodeKind::Divide);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 2));
    assert(isNumber(t->right.get(), 3));
    std::cout << "x/2/3 passed\n";
}

void testStillRejected() {
    const char* bad[] = {"x2", "xx", "2 3x", "2(x+1)",
                         "2/3x", "x/2x", "2*3/2x"};
    for (const char* s : bad) {
        bool threw = false;
        try {
            parseExpression(s);
        } catch (const CalcError&) {
            threw = true;
        }
        assert(threw);
    }
    std::cout << "error cases passed\n";
}

void testPowerBasic() {
    ExprTree t = parseOrDie("x^2");
    assert(isPower(t.get()));
    assert(isVariable(t->left.get()));
    assert(isNumber(t->right.get(), 2));
    std::cout << "x^2 passed\n";
}

void testPowerZeroExponent() {
    ExprTree t = parseOrDie("x^0");
    assert(isPower(t.get()));
    assert(isVariable(t->left.get()));
    assert(isNumber(t->right.get(), 0));
    std::cout << "x^0 passed\n";
}

void testPowerMultiDigit() {
    ExprTree t = parseOrDie("x^10");
    assert(isPower(t.get()));
    assert(isVariable(t->left.get()));
    assert(isNumber(t->right.get(), 10));
    std::cout << "x^10 passed\n";
}

void testPowerNumberBase() {
    ExprTree t = parseOrDie("2^3");
    assert(isPower(t.get()));
    assert(isNumber(t->left.get(), 2));
    assert(isNumber(t->right.get(), 3));
    std::cout << "2^3 passed\n";
}

void testNegateVariable() {
    ExprTree t = parseOrDie("-x");
    assert(isNegate(t.get()));
    assert(isVariable(t->left.get()));
    std::cout << "-x passed\n";
}

void testNegateNegateParen() {
    ExprTree t = parseOrDie("-(-x)");
    assert(isNegate(t.get()));
    assert(isNegate(t->left.get()));
    assert(isVariable(t->left->left.get()));
    std::cout << "-(-x) passed\n";
}

void testNegateParenExpr() {
    ExprTree t = parseOrDie("-(x+1)");
    assert(isNegate(t.get()));
    assert(t->left && t->left->kind == NodeKind::Add);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 1));
    std::cout << "-(x+1) passed\n";
}

void testNegatePower() {
    ExprTree t = parseOrDie("-x^2");
    assert(isNegate(t.get()));
    assert(isPower(t->left.get()));
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 2));
    std::cout << "-x^2 passed\n";
}

void testUnaryNegateInMul() {
    ExprTree t = parseOrDie("x*-x");
    assert(t->kind == NodeKind::Multiply);
    assert(isVariable(t->left.get()));
    assert(isNegate(t->right.get()));
    assert(isVariable(t->right->left.get()));
    std::cout << "x*-x passed\n";
}

void testPrecedenceMulPower() {
    ExprTree t = parseOrDie("2*x^2");
    assert(t->kind == NodeKind::Multiply);
    assert(isNumber(t->left.get(), 2));
    assert(isPower(t->right.get()));
    assert(isVariable(t->right->left.get()));
    assert(isNumber(t->right->right.get(), 2));
    std::cout << "2*x^2 passed\n";
}

void testNegatePowerMul() {
    ExprTree t = parseOrDie("-x^2*3");
    assert(t->kind == NodeKind::Multiply);
    assert(isNegate(t->left.get()));
    assert(isPower(t->left->left.get()));
    assert(isNumber(t->left->left->right.get(), 2));
    assert(isNumber(t->right.get(), 3));
    std::cout << "-x^2*3 passed\n";
}

void testPrecedenceParenPower() {
    ExprTree t = parseOrDie("(2*x)^2");
    assert(isPower(t.get()));
    assert(t->left && t->left->kind == NodeKind::Multiply);
    assert(isNumber(t->left->left.get(), 2));
    assert(isVariable(t->left->right.get()));
    assert(isNumber(t->right.get(), 2));
    std::cout << "(2*x)^2 passed\n";
}

void testPrecedenceAddPower() {
    ExprTree t = parseOrDie("x+x^2");
    assert(t->kind == NodeKind::Add);
    assert(isVariable(t->left.get()));
    assert(isPower(t->right.get()));
    assert(isVariable(t->right->left.get()));
    assert(isNumber(t->right->right.get(), 2));
    std::cout << "x+x^2 passed\n";
}

void testNestedParen() {
    ExprTree t = parseOrDie("((x+1))");
    assert(t->kind == NodeKind::Add);
    assert(isVariable(t->left.get()));
    assert(isNumber(t->right.get(), 1));
    std::cout << "((x+1)) passed\n";
}

void testNestedParen2() {
    ExprTree t = parseOrDie("((2*x)+1)");
    assert(t->kind == NodeKind::Add);
    assert(t->left && t->left->kind == NodeKind::Multiply);
    assert(isNumber(t->left->left.get(), 2));
    assert(isVariable(t->left->right.get()));
    assert(isNumber(t->right.get(), 1));
    std::cout << "((2*x)+1) passed\n";
}

void testParenMultiply() {
    ExprTree t = parseOrDie("(x+1)*(x-1)");
    assert(t->kind == NodeKind::Multiply);
    assert(t->left && t->left->kind == NodeKind::Add);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 1));
    assert(t->right && t->right->kind == NodeKind::Subtract);
    assert(isVariable(t->right->left.get()));
    assert(isNumber(t->right->right.get(), 1));
    std::cout << "(x+1)*(x-1) passed\n";
}

void testStillRejectedRound4() {
    const char* bad[] = {"x^-1", "x^", "x^2^3", "x^a", "x^ 2",
                         "(x+1", "x)", "x^x"};
    for (const char* s : bad) {
        bool threw = false;
        try {
            parseExpression(s);
        } catch (const CalcError&) {
            threw = true;
        }
        assert(threw);
    }
    std::cout << "round4 error cases passed\n";
}

void testDivNegativeDenominator() {
    ExprTree t = parseOrDie("x/-2");
    assert(isDivide(t.get()));
    assert(isVariable(t->left.get()));
    assert(isNegate(t->right.get()));
    assert(isNumber(t->right->left.get(), 2));
    std::cout << "x/-2 passed\n";
}

void testDivParenNegativeDenominator() {
    ExprTree t = parseOrDie("x/(-2)");
    assert(isDivide(t.get()));
    assert(isVariable(t->left.get()));
    assert(isNegate(t->right.get()));
    assert(isNumber(t->right->left.get(), 2));
    std::cout << "x/(-2) passed\n";
}

void testDivMulLeftAssoc() {
    ExprTree t = parseOrDie("x/2*3");
    assert(t->kind == NodeKind::Multiply);
    assert(isDivide(t->left.get()));
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 2));
    assert(isNumber(t->right.get(), 3));
    std::cout << "x/2*3 passed\n";
}

void testMulDivLeftAssoc() {
    ExprTree t = parseOrDie("x*2/3");
    assert(isDivide(t.get()));
    assert(t->left && t->left->kind == NodeKind::Multiply);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 2));
    assert(isNumber(t->right.get(), 3));
    std::cout << "x*2/3 passed\n";
}

void testAddDivPrecedence() {
    ExprTree t = parseOrDie("x+2/3");
    assert(t->kind == NodeKind::Add);
    assert(isVariable(t->left.get()));
    assert(isDivide(t->right.get()));
    assert(isNumber(t->right->left.get(), 2));
    assert(isNumber(t->right->right.get(), 3));
    std::cout << "x+2/3 passed\n";
}

void testPowerDivPrecedence() {
    ExprTree t = parseOrDie("x^2/2");
    assert(isDivide(t.get()));
    assert(isPower(t->left.get()));
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 2));
    assert(isNumber(t->right.get(), 2));
    std::cout << "x^2/2 passed\n";
}

void testNegateDiv() {
    ExprTree t = parseOrDie("-x/2");
    assert(isDivide(t.get()));
    assert(isNegate(t->left.get()));
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->right.get(), 2));
    std::cout << "-x/2 passed\n";
}

void testParenDiv() {
    ExprTree t = parseOrDie("(x+1)/2");
    assert(isDivide(t.get()));
    assert(t->left && t->left->kind == NodeKind::Add);
    assert(isVariable(t->left->left.get()));
    assert(isNumber(t->left->right.get(), 1));
    assert(isNumber(t->right.get(), 2));
    std::cout << "(x+1)/2 passed\n";
}

void testRejectIllegalDenominator() {
    const char* bad[] = {"x/0", "x/-0", "x/(x+1)", "x/x",
                         "x/(2*3)", "x/2^2", "x/"};
    for (const char* s : bad) {
        bool threw = false;
        try {
            parseExpression(s);
        } catch (const CalcError&) {
            threw = true;
        }
        assert(threw);
    }
    std::cout << "illegal denominator cases passed\n";
}

}  // namespace

int main() {
    test6x();
    test2Times3x();
    testXTimes2x();
    test2TimesNeg3x();
    testChainedImplicit();
    testNeg3x2();
    testPrecedenceAddMul();
    testParenExplicitRight();
    testParenExplicitLeft();
    testLeftAssocSubtract();
    testLeftAssocDivide();
    testStillRejected();
    testPowerBasic();
    testPowerZeroExponent();
    testPowerMultiDigit();
    testPowerNumberBase();
    testNegateVariable();
    testNegateNegateParen();
    testNegateParenExpr();
    testNegatePower();
    testUnaryNegateInMul();
    testPrecedenceMulPower();
    testNegatePowerMul();
    testPrecedenceParenPower();
    testPrecedenceAddPower();
    testNestedParen();
    testNestedParen2();
    testParenMultiply();
    testStillRejectedRound4();
    testDivNegativeDenominator();
    testDivParenNegativeDenominator();
    testDivMulLeftAssoc();
    testMulDivLeftAssoc();
    testAddDivPrecedence();
    testPowerDivPrecedence();
    testNegateDiv();
    testParenDiv();
    testRejectIllegalDenominator();
    std::cout << "All parseExpression tests passed.\n";
    return 0;
}
