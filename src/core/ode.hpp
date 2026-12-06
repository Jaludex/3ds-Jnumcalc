#pragma once

#include "core/eval.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace jnumcalc {

// ---- Constants ----

inline constexpr std::size_t kMaxOdeSteps = 128;

// ---- Types ----

enum class OdeMethod : std::uint8_t {
    euler,
    heun,
    rk4,
};

enum class OdeStatus : std::uint8_t {
    ok,
    invalid_config,
    eval_error,
    diverged,
};

struct OdePoint {
    double x = 0.0;
    double y = 0.0;
};

struct OdeConfig {
    OdeMethod method = OdeMethod::rk4;
    double x0 = 0.0;
    double y0 = 1.0;
    double x_end = 2.0;
    std::size_t steps = 20;
};

struct OdeResult {
    OdeStatus status = OdeStatus::eval_error;
    std::size_t count = 0;
    std::array<OdePoint, kMaxOdeSteps + 1> points{};

    [[nodiscard]] constexpr bool ok() const noexcept {
        return status == OdeStatus::ok;
    }
};

// ---- Public API ----

[[nodiscard]] OdeResult solve_ode(const CompiledExpr& rhs_expr, const EvalContext& base_ctx, const OdeConfig& cfg) noexcept;
[[nodiscard]] const char* ode_method_name(OdeMethod method) noexcept;
[[nodiscard]] const char* ode_status_message(OdeStatus status) noexcept;

} // namespace jnumcalc
