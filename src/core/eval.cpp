#include "core/eval.hpp"

#include <cmath>

namespace jnumcalc {

// ---- Basic numeric helpers ----

EvalResult safe_divide(double numerator, double denominator) noexcept {
    if (!std::isfinite(numerator) || !std::isfinite(denominator)) {
        return {0.0, EvalError::invalid_argument};
    }
    if (denominator == 0.0) {
        return {0.0, EvalError::division_by_zero};
    }

    const double result = numerator / denominator;
    if (!std::isfinite(result)) {
        return {0.0, EvalError::non_finite};
    }
    return {result, EvalError::none};
}

EvalResult evaluate_quadratic(double a, double b, double c, double x) noexcept {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c) || !std::isfinite(x)) {
        return {0.0, EvalError::invalid_argument};
    }

    // Horner's form minimizes floating-point rounding error and multiplications.
    const double result = (a * x + b) * x + c;
    if (!std::isfinite(result)) {
        return {0.0, EvalError::non_finite};
    }
    return {result, EvalError::none};
}

} // namespace jnumcalc
