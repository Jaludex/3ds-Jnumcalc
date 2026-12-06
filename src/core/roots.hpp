#pragma once

#include "core/eval.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace jnumcalc {

// ---- Constants ----

inline constexpr std::size_t kMaxRootIterations = 64;

// ---- Types ----

enum class RootMethod : std::uint8_t {
    bisection,
    fixed_point,
    newton_raphson,
    secant,
};

enum class RootStatus : std::uint8_t {
    converged,
    max_iterations,
    invalid_bracket,
    eval_error,
    zero_derivative,
    diverged,
};

struct RootIteration {
    std::size_t iter = 0;
    double x = 0.0;
    double fx = 0.0;
    double error = 0.0;
};

struct RootConfig {
    RootMethod method = RootMethod::bisection;
    double a = 1.0;
    double b = 2.0;
    double tol = 1e-6;
    std::size_t max_iter = 32;
};

struct RootResult {
    RootStatus status = RootStatus::eval_error;
    double root = 0.0;
    double fx = 0.0;
    std::size_t iterations = 0;
    std::array<RootIteration, kMaxRootIterations> table{};

    [[nodiscard]] constexpr bool converged() const noexcept {
        return status == RootStatus::converged;
    }
};

// ---- Public API ----

[[nodiscard]] RootResult solve_root(const CompiledExpr& expr, const EvalContext& base_ctx, const RootConfig& cfg) noexcept;
[[nodiscard]] const char* root_method_name(RootMethod method) noexcept;
[[nodiscard]] const char* root_status_message(RootStatus status) noexcept;

} // namespace jnumcalc
