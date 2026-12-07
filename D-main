#include "core.h"

#include <iostream>
#include <string>

int main() {
    std::string input;
    while (std::getline(std::cin, input)) {
        try {
            ExprTree expression = parseExpression(input);
            if (!expression) {
                throw CalcError("parser returned an empty expression tree");
            }

            ExprTree derivative = differentiate(*expression);
            if (!derivative) {
                throw CalcError("differentiator returned an empty expression tree",
                                expression->position);
            }

            Polynomial result = toPolynomial(*derivative);
            std::cout << formatPolynomial(result) << '\n';
        } catch (const CalcError& error) {
            std::cerr << "Error: " << error.what();
            if (error.position != CalcError::noPosition) {
                std::cerr << " (character " << (error.position + 1) << ')';
            }
            std::cerr << '\n';
        }
    }
    return 0;
}
