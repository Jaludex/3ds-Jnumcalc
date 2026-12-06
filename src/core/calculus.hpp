#pragma once

#include "core/eval.hpp"

#include <cstddef>
#include <cstdint>

namespace jnumcalc {

// ---- Types ----

enum class IntMethod : std::uint8_t {
    trapezoidal,
    simpson_13,
    simpson_38,
    romberg,
    gauss_legendre,
};

enum class CalcStatus : std::uint8_t {
    ok,
    invalid_interval,
    invalid_subdivisions,
    eval_error,
};

struct IntConfig {
    IntMethod method = IntMethod::trapezoidal;
    double a = 0.0;
    double b = 2.0;
    std::size_t n = 6;
};

struct IntResult {
    CalcStatus status = CalcStatus::eval_error;
    double value = 0.0;
    double error_est = 0.0;
    std::size_t evals = 0;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return status == CalcStatus::ok;
    }
};

struct DiffResult {
    CalcStatus status = CalcStatus::eval_error;
    double forward = 0.0;
    double backward = 0.0;
    double central = 0.0;
    double second = 0.0;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return status == CalcStatus::ok;
    }
};

// ---- Public API ----

[[nodiscard]] IntResult integrate(const CompiledExpr& expr, const EvalContext& base_ctx, const IntConfig& cfg) noexcept;
[[nodiscard]] DiffResult differentiate(const CompiledExpr& expr, const EvalContext& base_ctx, double x, double h = 1e-4) noexcept;
[[nodiscard]] const char* int_method_name(IntMethod method) noexcept;
[[nodiscard]] const char* calc_status_message(CalcStatus status) noexcept;

} // namespace jnumcalc
