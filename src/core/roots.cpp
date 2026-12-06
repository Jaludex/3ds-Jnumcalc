#include "core/roots.hpp"

#include <cmath>

namespace jnumcalc {

namespace {

constexpr double kDivergeLimit = 1e12;
constexpr double kDerivEps = 1e-14;

EvalResult eval_at(const CompiledExpr& expr, const EvalContext& base_ctx, double x) noexcept {
    EvalContext ctx = base_ctx;
    ctx.x = x;
    return evaluate(expr, ctx);
}

RootResult solve_bisection(
    const CompiledExpr& expr,
    const EvalContext& base_ctx,
    double a,
    double b,
    double tol,
    std::size_t max_iter
) noexcept {
    RootResult out{};

    const EvalResult fa_res = eval_at(expr, base_ctx, a);
    const EvalResult fb_res = eval_at(expr, base_ctx, b);
    if (!fa_res.ok() || !fb_res.ok()) {
        out.status = RootStatus::eval_error;
        return out;
    }

    double lo = a;
    double hi = b;
    double flo = fa_res.value;
    double fhi = fb_res.value;

    if (std::fabs(flo) <= tol) {
        out.status = RootStatus::converged;
        out.root = lo;
        out.fx = flo;
        out.iterations = 1;
        out.table[0] = RootIteration{1, lo, flo, 0.0};
        return out;
    }
    if (std::fabs(fhi) <= tol) {
        out.status = RootStatus::converged;
        out.root = hi;
        out.fx = fhi;
        out.iterations = 1;
        out.table[0] = RootIteration{1, hi, fhi, 0.0};
        return out;
    }

    if ((flo > 0.0 && fhi > 0.0) || (flo < 0.0 && fhi < 0.0)) {
        out.status = RootStatus::invalid_bracket;
        return out;
    }

    for (std::size_t k = 1; k <= max_iter; ++k) {
        const double mid = 0.5 * (lo + hi);
        const double err = 0.5 * std::fabs(hi - lo);
        const EvalResult fm_res = eval_at(expr, base_ctx, mid);
        if (!fm_res.ok()) {
            out.status = RootStatus::eval_error;
            return out;
        }

        const double fm = fm_res.value;
        out.table[out.iterations++] = RootIteration{k, mid, fm, err};
        out.root = mid;
        out.fx = fm;

        if (std::fabs(fm) <= tol || err <= tol) {
            out.status = RootStatus::converged;
            return out;
        }

        if ((flo < 0.0 && fm < 0.0) || (flo > 0.0 && fm > 0.0)) {
            lo = mid;
            flo = fm;
        } else {
            hi = mid;
            fhi = fm;
        }
    }

    out.status = RootStatus::max_iterations;
    return out;
}

RootResult solve_fixed_point(
    const CompiledExpr& expr,
    const EvalContext& base_ctx,
    double x0,
    double tol,
    std::size_t max_iter
) noexcept {
    RootResult out{};
    double x = x0;

    for (std::size_t k = 1; k <= max_iter; ++k) {
        const EvalResult gx = eval_at(expr, base_ctx, x);
        if (!gx.ok()) {
            out.status = RootStatus::eval_error;
            return out;
        }

        const double x_next = gx.value;
        const double err = std::fabs(x_next - x);
        const double res = x_next - x;
        if (!std::isfinite(x_next) || std::fabs(x_next) > kDivergeLimit) {
            out.status = RootStatus::diverged;
            return out;
        }

        out.table[out.iterations++] = RootIteration{k, x_next, res, err};
        out.root = x_next;
        out.fx = res;

        if (err <= tol) {
            out.status = RootStatus::converged;
            return out;
        }
        x = x_next;
    }

    out.status = RootStatus::max_iterations;
    return out;
}

RootResult solve_newton(
    const CompiledExpr& expr,
    const EvalContext& base_ctx,
    double x0,
    double tol,
    std::size_t max_iter
) noexcept {
    RootResult out{};
    double x = x0;

    for (std::size_t k = 1; k <= max_iter; ++k) {
        const EvalResult fx_res = eval_at(expr, base_ctx, x);
        if (!fx_res.ok()) {
            out.status = RootStatus::eval_error;
            return out;
        }

        const double h = 1e-6 * (std::fabs(x) > 1.0 ? std::fabs(x) : 1.0);
        const EvalResult fp = eval_at(expr, base_ctx, x + h);
        const EvalResult fm = eval_at(expr, base_ctx, x - h);
        if (!fp.ok() || !fm.ok()) {
            out.status = RootStatus::eval_error;
            return out;
        }

        const double df = (fp.value - fm.value) / (2.0 * h);
        if (!std::isfinite(df) || std::fabs(df) < kDerivEps) {
            out.status = RootStatus::zero_derivative;
            return out;
        }

        const double x_next = x - fx_res.value / df;
        const double err = std::fabs(x_next - x);
        if (!std::isfinite(x_next) || std::fabs(x_next) > kDivergeLimit) {
            out.status = RootStatus::diverged;
            return out;
        }

        const EvalResult fx_next = eval_at(expr, base_ctx, x_next);
        if (!fx_next.ok()) {
            out.status = RootStatus::eval_error;
            return out;
        }

        out.table[out.iterations++] = RootIteration{k, x_next, fx_next.value, err};
        out.root = x_next;
        out.fx = fx_next.value;

        if (err <= tol || std::fabs(fx_next.value) <= tol) {
            out.status = RootStatus::converged;
            return out;
        }
        x = x_next;
    }

    out.status = RootStatus::max_iterations;
    return out;
}

RootResult solve_secant(
    const CompiledExpr& expr,
    const EvalContext& base_ctx,
    double x0,
    double x1,
    double tol,
    std::size_t max_iter
) noexcept {
    RootResult out{};

    const EvalResult f0_res = eval_at(expr, base_ctx, x0);
    const EvalResult f1_res = eval_at(expr, base_ctx, x1);
    if (!f0_res.ok() || !f1_res.ok()) {
        out.status = RootStatus::eval_error;
        return out;
    }

    double f0 = f0_res.value;
    double f1 = f1_res.value;

    for (std::size_t k = 1; k <= max_iter; ++k) {
        const double denom = f1 - f0;
        if (!std::isfinite(denom) || std::fabs(denom) < kDerivEps) {
            out.status = RootStatus::zero_derivative;
            return out;
        }

        const double x2 = x1 - f1 * (x1 - x0) / denom;
        const double err = std::fabs(x2 - x1);
        if (!std::isfinite(x2) || std::fabs(x2) > kDivergeLimit) {
            out.status = RootStatus::diverged;
            return out;
        }

        const EvalResult f2_res = eval_at(expr, base_ctx, x2);
        if (!f2_res.ok()) {
            out.status = RootStatus::eval_error;
            return out;
        }

        out.table[out.iterations++] = RootIteration{k, x2, f2_res.value, err};
        out.root = x2;
        out.fx = f2_res.value;

        if (err <= tol || std::fabs(f2_res.value) <= tol) {
            out.status = RootStatus::converged;
            return out;
        }

        x0 = x1;
        f0 = f1;
        x1 = x2;
        f1 = f2_res.value;
    }

    out.status = RootStatus::max_iterations;
    return out;
}

} // namespace

// ---- Public API ----

RootResult solve_root(const CompiledExpr& expr, const EvalContext& base_ctx, const RootConfig& cfg) noexcept {
    RootResult out{};
    if (expr.empty() || !std::isfinite(cfg.tol) || cfg.tol <= 0.0 ||
        !std::isfinite(cfg.a) || !std::isfinite(cfg.b)) {
        out.status = RootStatus::eval_error;
        return out;
    }

    const std::size_t max_iter = (cfg.max_iter < 1)
        ? 1
        : ((cfg.max_iter > kMaxRootIterations) ? kMaxRootIterations : cfg.max_iter);

    switch (cfg.method) {
    case RootMethod::bisection:
        return solve_bisection(expr, base_ctx, cfg.a, cfg.b, cfg.tol, max_iter);
    case RootMethod::fixed_point:
        return solve_fixed_point(expr, base_ctx, cfg.a, cfg.tol, max_iter);
    case RootMethod::newton_raphson:
        return solve_newton(expr, base_ctx, cfg.a, cfg.tol, max_iter);
    case RootMethod::secant:
        return solve_secant(expr, base_ctx, cfg.a, cfg.b, cfg.tol, max_iter);
    }
    return out;
}

const char* root_method_name(RootMethod method) noexcept {
    switch (method) {
    case RootMethod::bisection:
        return "Bisection";
    case RootMethod::fixed_point:
        return "Fixed-Point";
    case RootMethod::newton_raphson:
        return "Newton-Raphson";
    case RootMethod::secant:
        return "Secant";
    }
    return "Unknown";
}

const char* root_status_message(RootStatus status) noexcept {
    switch (status) {
    case RootStatus::converged:
        return "Converged";
    case RootStatus::max_iterations:
        return "Max iterations reached";
    case RootStatus::invalid_bracket:
        return "f(a) and f(b) same sign";
    case RootStatus::eval_error:
        return "Evaluation error";
    case RootStatus::zero_derivative:
        return "Zero derivative / slope";
    case RootStatus::diverged:
        return "Method diverged";
    }
    return "Unknown";
}

} // namespace jnumcalc
