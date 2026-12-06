#include "core.h"

namespace {

ExprTree makeConstant(long long numerator, std::size_t position) {
    auto node = std::make_unique<ExprNode>();
    node->kind = NodeKind::Number;
    node->value = Rational{numerator, 1};
    node->position = position;
    return node;
}

}  // namespace

ExprTree differentiate(const ExprNode& expression) {
    switch (expression.kind) {
        case NodeKind::Number:
            return makeConstant(0, expression.position);

        case NodeKind::Variable:
            return makeConstant(1, expression.position);

        default:
            throw CalcError(
                "compound expression differentiation is outside the first-round scope",
                expression.position);
    }
}
