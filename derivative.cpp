#include "core.h"
ExprTree differentiate(const ExprNode& expression) {
    ExprTree result = std::make_unique<ExprNode>();
    if(expression.kind == NodeKind::Variable){
        result->value.numerator = 1;
    }

    else if(expression.kind == NodeKind::Add)
    {
        result->kind = NodeKind::Add;
        result->left = differentiate(*expression.left);
        result->right = differentiate(*expression.right);

      
    }

    

    else if(expression.kind == NodeKind::Subtract)
    {
        result->kind = NodeKind::Subtract;
        result->left = differentiate(*expression.left);
        result->right = differentiate(*expression.right);
    }

    else if(expression.kind != NodeKind::Number){
        throw CalcError("当前仅支持常数和变量和加减法求导",expression.position);

    }

   
    return result;
}   
