#include "core.h"
ExprTree differentiate(const ExprNode& expression) {
    ExprTree result = std::make_unique<ExprNode>();
    if(expression.kind == NodeKind::Variable){
        result->value.numerator = 1;
    }

    else if(expression.kind != NodeKind::Number){
        throw CalcError("当前仅支持常熟和变量求导",expression.position);

    }
    
    return result;
}   
