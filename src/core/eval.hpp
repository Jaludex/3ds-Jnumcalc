#pragma once

namespace jnumcalc {

// ---- Types ----

enum class EvalError {
    none = 0,
    invalid_argument,
    division_by_zero,
    non_finite,
};

struct EvalResult {
    double value = 0.0;
    EvalError error = EvalError::none;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return error == EvalError::none;
    }
};

// ---- Basic numeric helpers ----

[[nodiscard]] EvalResult safe_divide(double numerator, double denominator) noexcept;
[[nodiscard]] EvalResult evaluate_quadratic(double a, double b, double c, double x) noexcept;

} // namespace jnumcalc
