#include "core/roots.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

int g_failures = 0;

void check_true(bool condition, const char* expr, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL (line %d): %s\n", line, expr);
        ++g_failures;
    }
}

void check_near(double actual, double expected, double eps, const char* expr, int line) {
    if (!std::isfinite(actual) || std::fabs(actual - expected) > eps) {
        std::fprintf(stderr, "FAIL (line %d): %s (got %.12g, expected %.12g)\n", line, expr, actual, expected);
        ++g_failures;
    }
}

#define CHECK(cond) check_true((cond), #cond, __LINE__)
#define CHECK_NEAR(actual, expected, eps) check_near((actual), (expected), (eps), #actual " ~= " #expected, __LINE__)

// ---- Test cases ----

void test_cubic_root_methods() {
    const auto compiled = jnumcalc::compile_expr("x^3 - x - 2");
    CHECK(compiled.ok());

    const jnumcalc::EvalContext ctx{};
    constexpr double kExpectedRoot = 1.5213797068045676;

    // Bisection
    jnumcalc::RootConfig bis_cfg{};
    bis_cfg.method = jnumcalc::RootMethod::bisection;
    bis_cfg.a = 1.0;
    bis_cfg.b = 2.0;
    bis_cfg.tol = 1e-8;
    bis_cfg.max_iter = 40;
    const auto bis = jnumcalc::solve_root(compiled.expr, ctx, bis_cfg);
    CHECK(bis.converged());
    CHECK(bis.iterations > 0);
    CHECK_NEAR(bis.root, kExpectedRoot, 1e-7);
    CHECK_NEAR(bis.table[bis.iterations - 1].x, bis.root, 1e-12);

    // Newton-Raphson
    jnumcalc::RootConfig newt_cfg{};
    newt_cfg.method = jnumcalc::RootMethod::newton_raphson;
    newt_cfg.a = 1.5;
    newt_cfg.tol = 1e-10;
    newt_cfg.max_iter = 20;
    const auto newt = jnumcalc::solve_root(compiled.expr, ctx, newt_cfg);
    CHECK(newt.converged());
    CHECK(newt.iterations > 0 && newt.iterations < 10);
    CHECK_NEAR(newt.root, kExpectedRoot, 1e-9);

    // Secant
    jnumcalc::RootConfig sec_cfg{};
    sec_cfg.method = jnumcalc::RootMethod::secant;
    sec_cfg.a = 1.0;
    sec_cfg.b = 2.0;
    sec_cfg.tol = 1e-10;
    sec_cfg.max_iter = 20;
    const auto sec = jnumcalc::solve_root(compiled.expr, ctx, sec_cfg);
    CHECK(sec.converged());
    CHECK(sec.iterations > 0 && sec.iterations < 15);
    CHECK_NEAR(sec.root, kExpectedRoot, 1e-9);
}

void test_fixed_point() {
    const auto compiled = jnumcalc::compile_expr("cos(x)");
    CHECK(compiled.ok());

    jnumcalc::RootConfig cfg{};
    cfg.method = jnumcalc::RootMethod::fixed_point;
    cfg.a = 0.5;
    cfg.tol = 1e-7;
    cfg.max_iter = 64;

    const auto res = jnumcalc::solve_root(compiled.expr, jnumcalc::EvalContext{}, cfg);
    CHECK(res.converged());
    CHECK_NEAR(res.root, 0.7390851332151607, 1e-6);
}

void test_error_and_edge_cases() {
    const jnumcalc::EvalContext ctx{};

    // Invalid bracket: x^2 + 1 > 0 everywhere
    const auto pos_fn = jnumcalc::compile_expr("x^2 + 1");
    CHECK(pos_fn.ok());
    jnumcalc::RootConfig bad_bracket{};
    bad_bracket.method = jnumcalc::RootMethod::bisection;
    bad_bracket.a = 0.0;
    bad_bracket.b = 2.0;
    const auto r_bracket = jnumcalc::solve_root(pos_fn.expr, ctx, bad_bracket);
    CHECK(r_bracket.status == jnumcalc::RootStatus::invalid_bracket);

    // Zero derivative at x0 = 0 for x^2
    const auto sq_fn = jnumcalc::compile_expr("x^2");
    CHECK(sq_fn.ok());
    jnumcalc::RootConfig zero_deriv{};
    zero_deriv.method = jnumcalc::RootMethod::newton_raphson;
    zero_deriv.a = 0.0;
    const auto r_deriv = jnumcalc::solve_root(sq_fn.expr, ctx, zero_deriv);
    CHECK(r_deriv.status == jnumcalc::RootStatus::zero_derivative);

    // Diverging fixed point: g(x) = 2*x + 1 starting at x0 = 1
    const auto div_fn = jnumcalc::compile_expr("2*x + 1");
    CHECK(div_fn.ok());
    jnumcalc::RootConfig div_cfg{};
    div_cfg.method = jnumcalc::RootMethod::fixed_point;
    div_cfg.a = 1.0;
    div_cfg.max_iter = 64;
    const auto r_div = jnumcalc::solve_root(div_fn.expr, ctx, div_cfg);
    CHECK(r_div.status == jnumcalc::RootStatus::diverged);

    // Max iterations reached on bisection
    const auto cub_fn = jnumcalc::compile_expr("x^3 - x - 2");
    CHECK(cub_fn.ok());
    jnumcalc::RootConfig short_cfg{};
    short_cfg.method = jnumcalc::RootMethod::bisection;
    short_cfg.a = 1.0;
    short_cfg.b = 2.0;
    short_cfg.tol = 1e-12;
    short_cfg.max_iter = 2;
    const auto r_short = jnumcalc::solve_root(cub_fn.expr, ctx, short_cfg);
    CHECK(r_short.status == jnumcalc::RootStatus::max_iterations);
    CHECK(r_short.iterations == 2);
}

void test_textbook_benchmarks(bool print_report) {
    const jnumcalc::EvalContext ctx{};

    auto report_row = [&](const char* fn_name, jnumcalc::RootMethod method, const jnumcalc::RootResult& r) {
        if (!print_report) {
            return;
        }
        std::printf("%-14s | %-14s | %.12f | %.2e | %zu\n",
                    fn_name,
                    jnumcalc::root_method_name(method),
                    r.root,
                    std::fabs(r.fx),
                    r.iterations);
    };

    if (print_report) {
        std::printf("Function       | Method         | Root           | |f(root)| | Iters\n");
        std::printf("---------------+----------------+----------------+-----------+------\n");
    }

    // 1. x^2 - 2 = 0 -> sqrt(2)
    const auto sqrt2_fn = jnumcalc::compile_expr("x^2 - 2");
    CHECK(sqrt2_fn.ok());
    const double exact_sqrt2 = std::sqrt(2.0);

    const auto bis = jnumcalc::solve_root(sqrt2_fn.expr, ctx, {jnumcalc::RootMethod::bisection, 1.0, 2.0, 1e-10, 64});
    const auto newt = jnumcalc::solve_root(sqrt2_fn.expr, ctx, {jnumcalc::RootMethod::newton_raphson, 1.5, 0.0, 1e-10, 64});
    const auto sec = jnumcalc::solve_root(sqrt2_fn.expr, ctx, {jnumcalc::RootMethod::secant, 1.0, 2.0, 1e-10, 64});

    CHECK(bis.converged() && newt.converged() && sec.converged());
    CHECK_NEAR(bis.root, exact_sqrt2, 1e-9);
    CHECK_NEAR(newt.root, exact_sqrt2, 1e-9);
    CHECK_NEAR(sec.root, exact_sqrt2, 1e-9);
    CHECK(newt.iterations <= sec.iterations && sec.iterations < bis.iterations);
    report_row("x^2 - 2", jnumcalc::RootMethod::bisection, bis);
    report_row("x^2 - 2", jnumcalc::RootMethod::newton_raphson, newt);
    report_row("x^2 - 2", jnumcalc::RootMethod::secant, sec);

    // 2. ln(x) - 1 = 0 -> e
    const auto ln_fn = jnumcalc::compile_expr("ln(x) - 1");
    CHECK(ln_fn.ok());
    const double exact_e = std::exp(1.0);

    const auto ln_newt = jnumcalc::solve_root(ln_fn.expr, ctx, {jnumcalc::RootMethod::newton_raphson, 2.0, 0.0, 1e-10, 64});
    const auto ln_sec = jnumcalc::solve_root(ln_fn.expr, ctx, {jnumcalc::RootMethod::secant, 2.0, 3.0, 1e-10, 64});
    CHECK(ln_newt.converged() && ln_sec.converged());
    CHECK_NEAR(ln_newt.root, exact_e, 1e-9);
    CHECK_NEAR(ln_sec.root, exact_e, 1e-9);
    report_row("ln(x) - 1", jnumcalc::RootMethod::newton_raphson, ln_newt);
    report_row("ln(x) - 1", jnumcalc::RootMethod::secant, ln_sec);

    // 3. exp(-x) - x = 0 (Omega constant)
    const auto fp_fn = jnumcalc::compile_expr("exp(-x)");
    const auto omega_fn = jnumcalc::compile_expr("exp(-x) - x");
    CHECK(fp_fn.ok() && omega_fn.ok());

    const auto om_fp = jnumcalc::solve_root(fp_fn.expr, ctx, {jnumcalc::RootMethod::fixed_point, 0.5, 0.0, 1e-9, 64});
    const auto om_newt = jnumcalc::solve_root(omega_fn.expr, ctx, {jnumcalc::RootMethod::newton_raphson, 0.5, 0.0, 1e-10, 64});
    CHECK(om_fp.converged() && om_newt.converged());
    CHECK_NEAR(om_fp.root, om_newt.root, 1e-8);
    CHECK_NEAR(std::exp(-om_newt.root) - om_newt.root, 0.0, 1e-10);
    report_row("exp(-x)", jnumcalc::RootMethod::fixed_point, om_fp);
    report_row("exp(-x) - x", jnumcalc::RootMethod::newton_raphson, om_newt);
}

} // namespace

int main(int argc, char** argv) {
    const bool print_report = (argc > 1 && std::strcmp(argv[1], "--report") == 0);

    test_cubic_root_methods();
    test_fixed_point();
    test_error_and_edge_cases();
    test_textbook_benchmarks(print_report);

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
