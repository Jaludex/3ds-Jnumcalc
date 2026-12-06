#include "core/calculus.hpp"

#include <array>
#include <cmath>

namespace jnumcalc {

namespace {

EvalResult eval_at(const CompiledExpr& expr, const EvalContext& base_ctx, double x) noexcept {
    EvalContext ctx = base_ctx;
    ctx.x = x;
    return evaluate(expr, ctx);
}

IntResult integrate_trapezoidal(const CompiledExpr& expr, const EvalContext& base_ctx, double a, double b, std::size_t n) noexcept {
    if (n < 1) {
        return {CalcStatus::invalid_subdivisions, 0.0, 0.0, 0};
    }
    const std::size_t steps = (n > 4096) ? 4096 : n;
    const double h = (b - a) / static_cast<double>(steps);

    const EvalResult fa = eval_at(expr, base_ctx, a);
    const EvalResult fb = eval_at(expr, base_ctx, b);
    if (!fa.ok() || !fb.ok()) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }

    double sum = 0.5 * (fa.value + fb.value);
    for (std::size_t i = 1; i < steps; ++i) {
        const EvalResult fx = eval_at(expr, base_ctx, a + static_cast<double>(i) * h);
        if (!fx.ok()) {
            return {CalcStatus::eval_error, 0.0, 0.0, 0};
        }
        sum += fx.value;
    }

    const double val = sum * h;
    if (!std::isfinite(val)) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }
    return {CalcStatus::ok, val, 0.0, steps + 1};
}

IntResult integrate_simpson_13(const CompiledExpr& expr, const EvalContext& base_ctx, double a, double b, std::size_t n) noexcept {
    if (n < 2 || (n % 2) != 0) {
        return {CalcStatus::invalid_subdivisions, 0.0, 0.0, 0};
    }
    const std::size_t steps = (n > 4096) ? 4096 : n;
    const double h = (b - a) / static_cast<double>(steps);

    const EvalResult fa = eval_at(expr, base_ctx, a);
    const EvalResult fb = eval_at(expr, base_ctx, b);
    if (!fa.ok() || !fb.ok()) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }

    double sum = fa.value + fb.value;
    for (std::size_t i = 1; i < steps; ++i) {
        const EvalResult fx = eval_at(expr, base_ctx, a + static_cast<double>(i) * h);
        if (!fx.ok()) {
            return {CalcStatus::eval_error, 0.0, 0.0, 0};
        }
        sum += ((i % 2) == 1 ? 4.0 : 2.0) * fx.value;
    }

    const double val = sum * h / 3.0;
    if (!std::isfinite(val)) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }
    return {CalcStatus::ok, val, 0.0, steps + 1};
}

IntResult integrate_simpson_38(const CompiledExpr& expr, const EvalContext& base_ctx, double a, double b, std::size_t n) noexcept {
    if (n < 3 || (n % 3) != 0) {
        return {CalcStatus::invalid_subdivisions, 0.0, 0.0, 0};
    }
    const std::size_t steps = (n > 4095) ? 4095 : n;
    const double h = (b - a) / static_cast<double>(steps);

    const EvalResult fa = eval_at(expr, base_ctx, a);
    const EvalResult fb = eval_at(expr, base_ctx, b);
    if (!fa.ok() || !fb.ok()) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }

    double sum = fa.value + fb.value;
    for (std::size_t i = 1; i < steps; ++i) {
        const EvalResult fx = eval_at(expr, base_ctx, a + static_cast<double>(i) * h);
        if (!fx.ok()) {
            return {CalcStatus::eval_error, 0.0, 0.0, 0};
        }
        sum += ((i % 3) == 0 ? 2.0 : 3.0) * fx.value;
    }

    const double val = sum * 3.0 * h / 8.0;
    if (!std::isfinite(val)) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }
    return {CalcStatus::ok, val, 0.0, steps + 1};
}

IntResult integrate_romberg(const CompiledExpr& expr, const EvalContext& base_ctx, double a, double b, std::size_t levels_in) noexcept {
    const std::size_t levels = (levels_in < 2) ? 2 : ((levels_in > 6) ? 6 : levels_in);
    std::array<std::array<double, 6>, 6> r{};
    std::size_t evals = 0;

    const EvalResult fa = eval_at(expr, base_ctx, a);
    const EvalResult fb = eval_at(expr, base_ctx, b);
    if (!fa.ok() || !fb.ok()) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }
    evals += 2;

    double h = b - a;
    r[0][0] = 0.5 * h * (fa.value + fb.value);

    for (std::size_t k = 1; k < levels; ++k) {
        h *= 0.5;
        const std::size_t new_pts = std::size_t{1} << (k - 1);
        double mid_sum = 0.0;
        for (std::size_t i = 0; i < new_pts; ++i) {
            const double x = a + static_cast<double>(2 * i + 1) * h;
            const EvalResult fx = eval_at(expr, base_ctx, x);
            if (!fx.ok()) {
                return {CalcStatus::eval_error, 0.0, 0.0, 0};
            }
            mid_sum += fx.value;
            ++evals;
        }
        r[k][0] = 0.5 * r[k - 1][0] + h * mid_sum;

        double factor = 4.0;
        for (std::size_t j = 1; j <= k; ++j) {
            r[k][j] = r[k][j - 1] + (r[k][j - 1] - r[k - 1][j - 1]) / (factor - 1.0);
            factor *= 4.0;
        }
    }

    const double val = r[levels - 1][levels - 1];
    const double err = std::fabs(val - r[levels - 2][levels - 2]);
    if (!std::isfinite(val)) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }
    return {CalcStatus::ok, val, err, evals};
}

IntResult integrate_gauss(const CompiledExpr& expr, const EvalContext& base_ctx, double a, double b, std::size_t pts_in) noexcept {
    const std::size_t pts = (pts_in < 2) ? 2 : ((pts_in > 5) ? 5 : pts_in);

    constexpr double kNodes2[2] = {-0.57735026918962576, 0.57735026918962576};
    constexpr double kWeights2[2] = {1.0, 1.0};

    constexpr double kNodes3[3] = {-0.77459666924148338, 0.0, 0.77459666924148338};
    constexpr double kWeights3[3] = {5.0 / 9.0, 8.0 / 9.0, 5.0 / 9.0};

    constexpr double kNodes4[4] = {
        -0.86113631159405258, -0.33998104358485626,
         0.33998104358485626,  0.86113631159405258
    };
    constexpr double kWeights4[4] = {
        0.34785484513745386, 0.65214515486254614,
        0.65214515486254614, 0.34785484513745386
    };

    constexpr double kNodes5[5] = {
        -0.90617984593866399, -0.53846931010568309, 0.0,
         0.53846931010568309,  0.90617984593866399
    };
    constexpr double kWeights5[5] = {
        0.23692688505618908, 0.47862867049936647, 0.56888888888888889,
        0.47862867049936647, 0.23692688505618908
    };

    const double* nodes = kNodes2;
    const double* weights = kWeights2;
    if (pts == 3) {
        nodes = kNodes3;
        weights = kWeights3;
    } else if (pts == 4) {
        nodes = kNodes4;
        weights = kWeights4;
    } else if (pts == 5) {
        nodes = kNodes5;
        weights = kWeights5;
    }

    const double half = 0.5 * (b - a);
    const double mid = 0.5 * (a + b);
    double sum = 0.0;
    for (std::size_t i = 0; i < pts; ++i) {
        const EvalResult fx = eval_at(expr, base_ctx, mid + half * nodes[i]);
        if (!fx.ok()) {
            return {CalcStatus::eval_error, 0.0, 0.0, 0};
        }
        sum += weights[i] * fx.value;
    }

    const double val = half * sum;
    if (!std::isfinite(val)) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0};
    }
    return {CalcStatus::ok, val, 0.0, pts};
}

} // namespace

// ---- Public API ----

IntResult integrate(const CompiledExpr& expr, const EvalContext& base_ctx, const IntConfig& cfg) noexcept {
    if (expr.empty() || !std::isfinite(cfg.a) || !std::isfinite(cfg.b)) {
        return {CalcStatus::invalid_interval, 0.0, 0.0, 0};
    }
    if (cfg.a == cfg.b) {
        return {CalcStatus::ok, 0.0, 0.0, 0};
    }

    switch (cfg.method) {
    case IntMethod::trapezoidal:
        return integrate_trapezoidal(expr, base_ctx, cfg.a, cfg.b, cfg.n);
    case IntMethod::simpson_13:
        return integrate_simpson_13(expr, base_ctx, cfg.a, cfg.b, cfg.n);
    case IntMethod::simpson_38:
        return integrate_simpson_38(expr, base_ctx, cfg.a, cfg.b, cfg.n);
    case IntMethod::romberg:
        return integrate_romberg(expr, base_ctx, cfg.a, cfg.b, cfg.n);
    case IntMethod::gauss_legendre:
        return integrate_gauss(expr, base_ctx, cfg.a, cfg.b, cfg.n);
    }
    return {CalcStatus::eval_error, 0.0, 0.0, 0};
}

DiffResult differentiate(const CompiledExpr& expr, const EvalContext& base_ctx, double x, double h) noexcept {
    if (expr.empty() || !std::isfinite(x) || !std::isfinite(h) || h <= 0.0) {
        return {CalcStatus::invalid_interval, 0.0, 0.0, 0.0, 0.0};
    }

    const EvalResult f0 = eval_at(expr, base_ctx, x);
    const EvalResult fp = eval_at(expr, base_ctx, x + h);
    const EvalResult fm = eval_at(expr, base_ctx, x - h);
    if (!f0.ok() || !fp.ok() || !fm.ok()) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0.0, 0.0};
    }

    DiffResult out{};
    out.forward = (fp.value - f0.value) / h;
    out.backward = (f0.value - fm.value) / h;
    out.central = (fp.value - fm.value) / (2.0 * h);
    out.second = (fp.value - 2.0 * f0.value + fm.value) / (h * h);

    if (!std::isfinite(out.forward) || !std::isfinite(out.backward) ||
        !std::isfinite(out.central) || !std::isfinite(out.second)) {
        return {CalcStatus::eval_error, 0.0, 0.0, 0.0, 0.0};
    }
    out.status = CalcStatus::ok;
    return out;
}

const char* int_method_name(IntMethod method) noexcept {
    switch (method) {
    case IntMethod::trapezoidal:
        return "Trapezoidal";
    case IntMethod::simpson_13:
        return "Simpson 1/3";
    case IntMethod::simpson_38:
        return "Simpson 3/8";
    case IntMethod::romberg:
        return "Romberg";
    case IntMethod::gauss_legendre:
        return "Gauss-Legendre";
    }
    return "Unknown";
}

const char* calc_status_message(CalcStatus status) noexcept {
    switch (status) {
    case CalcStatus::ok:
        return "OK";
    case CalcStatus::invalid_interval:
        return "Invalid interval";
    case CalcStatus::invalid_subdivisions:
        return "Invalid subdivisions n";
    case CalcStatus::eval_error:
        return "Evaluation error";
    }
    return "Unknown";
}

} // namespace jnumcalc
