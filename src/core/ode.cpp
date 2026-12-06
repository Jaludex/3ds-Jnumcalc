#include "core/ode.hpp"

#include <cmath>

namespace jnumcalc {

namespace {

constexpr double kDivergeLimit = 1e12;

EvalResult eval_rhs(const CompiledExpr& rhs_expr, const EvalContext& base_ctx, double x, double y) noexcept {
    EvalContext ctx = base_ctx;
    ctx.x = x;
    ctx.set_param('y', y);
    return evaluate(rhs_expr, ctx);
}

} // namespace

// ---- Public API ----

OdeResult solve_ode(const CompiledExpr& rhs_expr, const EvalContext& base_ctx, const OdeConfig& cfg) noexcept {
    OdeResult res{};
    if (rhs_expr.empty() || !std::isfinite(cfg.x0) || !std::isfinite(cfg.y0) ||
        !std::isfinite(cfg.x_end) || cfg.x_end == cfg.x0 || cfg.steps < 1) {
        res.status = OdeStatus::invalid_config;
        return res;
    }

    const std::size_t steps = (cfg.steps > kMaxOdeSteps) ? kMaxOdeSteps : cfg.steps;
    const double h = (cfg.x_end - cfg.x0) / static_cast<double>(steps);

    double x = cfg.x0;
    double y = cfg.y0;
    res.points[0] = OdePoint{x, y};
    res.count = 1;

    for (std::size_t i = 0; i < steps; ++i) {
        const EvalResult k1_res = eval_rhs(rhs_expr, base_ctx, x, y);
        if (!k1_res.ok()) {
            res.status = OdeStatus::eval_error;
            return res;
        }
        const double k1 = k1_res.value;

        double y_next = y;
        if (cfg.method == OdeMethod::euler) {
            y_next = y + h * k1;
        } else if (cfg.method == OdeMethod::heun) {
            const EvalResult k2_res = eval_rhs(rhs_expr, base_ctx, x + h, y + h * k1);
            if (!k2_res.ok()) {
                res.status = OdeStatus::eval_error;
                return res;
            }
            y_next = y + 0.5 * h * (k1 + k2_res.value);
        } else {
            const EvalResult k2_res = eval_rhs(rhs_expr, base_ctx, x + 0.5 * h, y + 0.5 * h * k1);
            if (!k2_res.ok()) {
                res.status = OdeStatus::eval_error;
                return res;
            }
            const EvalResult k3_res = eval_rhs(rhs_expr, base_ctx, x + 0.5 * h, y + 0.5 * h * k2_res.value);
            if (!k3_res.ok()) {
                res.status = OdeStatus::eval_error;
                return res;
            }
            const EvalResult k4_res = eval_rhs(rhs_expr, base_ctx, x + h, y + h * k3_res.value);
            if (!k4_res.ok()) {
                res.status = OdeStatus::eval_error;
                return res;
            }
            y_next = y + (h / 6.0) * (k1 + 2.0 * k2_res.value + 2.0 * k3_res.value + k4_res.value);
        }

        if (!std::isfinite(y_next) || std::fabs(y_next) > kDivergeLimit) {
            res.status = OdeStatus::diverged;
            return res;
        }

        x = cfg.x0 + static_cast<double>(i + 1) * h;
        y = y_next;
        res.points[res.count++] = OdePoint{x, y};
    }

    res.status = OdeStatus::ok;
    return res;
}

const char* ode_method_name(OdeMethod method) noexcept {
    switch (method) {
    case OdeMethod::euler:
        return "Euler";
    case OdeMethod::heun:
        return "Heun (RK2)";
    case OdeMethod::rk4:
        return "Runge-Kutta 4";
    }
    return "Unknown";
}

const char* ode_status_message(OdeStatus status) noexcept {
    switch (status) {
    case OdeStatus::ok:
        return "Solved";
    case OdeStatus::invalid_config:
        return "Invalid ODE config";
    case OdeStatus::eval_error:
        return "Evaluation error";
    case OdeStatus::diverged:
        return "Solution diverged";
    }
    return "Unknown";
}

} // namespace jnumcalc
