#include "core.h"

#include <limits>

namespace {

using Unsigned = unsigned long long;

constexpr long long kMin = std::numeric_limits<long long>::min();
constexpr long long kMax = std::numeric_limits<long long>::max();

Unsigned magnitude(long long value) {
    if (value >= 0) {
        return static_cast<Unsigned>(value);
    }
    // This form also works for LLONG_MIN, whose positive magnitude does not
    // fit in a signed long long.
    return static_cast<Unsigned>(-(value + 1)) + 1ULL;
}

Unsigned gcdUnsigned(Unsigned a, Unsigned b) {
    while (b != 0) {
        const Unsigned remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

long long signedFromMagnitude(Unsigned value, bool negative) {
    const Unsigned minMagnitude = magnitude(kMin);
    if (negative) {
        if (value > minMagnitude) {
            throw CalcError("rational arithmetic overflow");
        }
        if (value == minMagnitude) {
            return kMin;
        }
        return -static_cast<long long>(value);
    }

    if (value > static_cast<Unsigned>(kMax)) {
        throw CalcError("rational arithmetic overflow");
    }
    return static_cast<long long>(value);
}

long long divideByMagnitude(long long value, Unsigned divisor) {
    if (divisor == 0) {
        throw CalcError("internal error: division by zero while reducing a rational");
    }
    if (value == 0) {
        return 0;
    }

    // The only unsigned divisor larger than LLONG_MAX that can occur here is
    // |LLONG_MIN|, and exact division is possible only for LLONG_MIN itself.
    if (divisor > static_cast<Unsigned>(kMax)) {
        if (divisor == magnitude(kMin) && value == kMin) {
            return -1;
        }
        throw CalcError("rational arithmetic overflow");
    }
    return value / static_cast<long long>(divisor);
}

long long checkedAdd(long long a, long long b) {
    if ((b > 0 && a > kMax - b) || (b < 0 && a < kMin - b)) {
        throw CalcError("rational arithmetic overflow");
    }
    return a + b;
}

long long checkedSubtract(long long a, long long b) {
    if ((b < 0 && a > kMax + b) || (b > 0 && a < kMin + b)) {
        throw CalcError("rational arithmetic overflow");
    }
    return a - b;
}

long long checkedMultiply(long long a, long long b) {
    if (a == 0 || b == 0) {
        return 0;
    }
    if ((a == -1 && b == kMin) || (b == -1 && a == kMin)) {
        throw CalcError("rational arithmetic overflow");
    }

    if (a > 0) {
        if ((b > 0 && a > kMax / b) || (b < 0 && b < kMin / a)) {
            throw CalcError("rational arithmetic overflow");
        }
    } else {
        if ((b > 0 && a < kMin / b) || (b < 0 && a < kMax / b)) {
            throw CalcError("rational arithmetic overflow");
        }
    }
    return a * b;
}

Rational normalized(const Rational& value) {
    return makeRational(value.numerator, value.denominator);
}

}  // namespace

Rational makeRational(long long numerator, long long denominator) {
    if (denominator == 0) {
        throw CalcError("rational denominator cannot be zero");
    }
    if (numerator == 0) {
        return Rational{0, 1};
    }

    const bool negative = (numerator < 0) != (denominator < 0);
    Unsigned numeratorMagnitude = magnitude(numerator);
    Unsigned denominatorMagnitude = magnitude(denominator);
    const Unsigned divisor = gcdUnsigned(numeratorMagnitude, denominatorMagnitude);
    numeratorMagnitude /= divisor;
    denominatorMagnitude /= divisor;

    if (denominatorMagnitude > static_cast<Unsigned>(kMax)) {
        throw CalcError("rational denominator is outside the supported range");
    }

    return Rational{signedFromMagnitude(numeratorMagnitude, negative),
                    static_cast<long long>(denominatorMagnitude)};
}

Rational addRational(const Rational& a, const Rational& b) {
    const Rational lhs = normalized(a);
    const Rational rhs = normalized(b);
    const Unsigned common = gcdUnsigned(magnitude(lhs.denominator),
                                        magnitude(rhs.denominator));
    const long long leftScale = rhs.denominator / static_cast<long long>(common);
    const long long rightScale = lhs.denominator / static_cast<long long>(common);

    const long long leftNumerator = checkedMultiply(lhs.numerator, leftScale);
    const long long rightNumerator = checkedMultiply(rhs.numerator, rightScale);
    const long long numerator = checkedAdd(leftNumerator, rightNumerator);
    const long long denominator = checkedMultiply(lhs.denominator, leftScale);
    return makeRational(numerator, denominator);
}

Rational subtractRational(const Rational& a, const Rational& b) {
    const Rational lhs = normalized(a);
    const Rational rhs = normalized(b);
    const Unsigned common = gcdUnsigned(magnitude(lhs.denominator),
                                        magnitude(rhs.denominator));
    const long long leftScale = rhs.denominator / static_cast<long long>(common);
    const long long rightScale = lhs.denominator / static_cast<long long>(common);

    const long long leftNumerator = checkedMultiply(lhs.numerator, leftScale);
    const long long rightNumerator = checkedMultiply(rhs.numerator, rightScale);
    const long long numerator = checkedSubtract(leftNumerator, rightNumerator);
    const long long denominator = checkedMultiply(lhs.denominator, leftScale);
    return makeRational(numerator, denominator);
}

Rational multiplyRational(const Rational& a, const Rational& b) {
    const Rational lhs = normalized(a);
    const Rational rhs = normalized(b);

    // Cross-cancel before multiplying to keep intermediate values smaller.
    const Unsigned cancelLeft = gcdUnsigned(magnitude(lhs.numerator),
                                           magnitude(rhs.denominator));
    const Unsigned cancelRight = gcdUnsigned(magnitude(rhs.numerator),
                                            magnitude(lhs.denominator));

    const long long leftNumerator = divideByMagnitude(lhs.numerator, cancelLeft);
    const long long rightNumerator = divideByMagnitude(rhs.numerator, cancelRight);
    const long long leftDenominator =
        lhs.denominator / static_cast<long long>(cancelRight);
    const long long rightDenominator =
        rhs.denominator / static_cast<long long>(cancelLeft);

    return makeRational(checkedMultiply(leftNumerator, rightNumerator),
                        checkedMultiply(leftDenominator, rightDenominator));
}

Rational divideRational(const Rational& a, const Rational& b) {
    const Rational lhs = normalized(a);
    const Rational rhs = normalized(b);
    if (rhs.numerator == 0) {
        throw CalcError("division by zero");
    }

    // a/b ÷ c/d = (a*d)/(b*c); cancel common factors before multiplying.
    const Unsigned cancelNumerators = gcdUnsigned(magnitude(lhs.numerator),
                                                  magnitude(rhs.numerator));
    const Unsigned cancelDenominators = gcdUnsigned(magnitude(lhs.denominator),
                                                    magnitude(rhs.denominator));

    const long long leftNumerator =
        divideByMagnitude(lhs.numerator, cancelNumerators);
    const long long rightDenominator =
        rhs.denominator / static_cast<long long>(cancelDenominators);
    const long long leftDenominator =
        lhs.denominator / static_cast<long long>(cancelDenominators);
    const long long rightNumerator =
        divideByMagnitude(rhs.numerator, cancelNumerators);

    return makeRational(checkedMultiply(leftNumerator, rightDenominator),
                        checkedMultiply(leftDenominator, rightNumerator));
}
