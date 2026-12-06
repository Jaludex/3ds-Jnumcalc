#include "core/ode.hpp"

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

void test_exponential_ode(bool print_report) {
    // y' = y, y(0) = 1 -> y(2) = e^2
    const auto rhs = jnumcalc::compile_expr("y");
    CHECK(rhs.ok());
    const jnumcalc::EvalContext ctx{};
    const double exact = std::exp(2.0);

    const auto r_euler = jnumcalc::solve_ode(rhs.expr, ctx, {jnumcalc::OdeMethod::euler, 0.0, 1.0, 2.0, 20});
    const auto r_heun = jnumcalc::solve_ode(rhs.expr, ctx, {jnumcalc::OdeMethod::heun, 0.0, 1.0, 2.0, 20});
    const auto r_rk4 = jnumcalc::solve_ode(rhs.expr, ctx, {jnumcalc::OdeMethod::rk4, 0.0, 1.0, 2.0, 20});

    CHECK(r_euler.ok() && r_heun.ok() && r_rk4.ok());
    CHECK(r_rk4.count == 21);

    const double err_euler = std::fabs(r_euler.points[20].y - exact);
    const double err_heun = std::fabs(r_heun.points[20].y - exact);
    const double err_rk4 = std::fabs(r_rk4.points[20].y - exact);

    CHECK(err_rk4 < err_heun && err_heun < err_euler);
    CHECK(err_rk4 < 2e-5);

    if (print_report) {
        std::printf("ODE y'=y, y(2) exact = %.12f\n", exact);
        std::printf("Euler(20)  = %.12f (|err| = %.2e)\n", r_euler.points[20].y, err_euler);
        std::printf("Heun(20)   = %.12f (|err| = %.2e)\n", r_heun.points[20].y, err_heun);
        std::printf("RK4(20)    = %.12f (|err| = %.2e)\n", r_rk4.points[20].y, err_rk4);
    }
}

void test_gaussian_decay_ode() {
    // y' = -2*x*y, y(0) = 1 -> y(x) = exp(-x^2), y(1) = exp(-1)
    const auto rhs = jnumcalc::compile_expr("-2*x*y");
    CHECK(rhs.ok());
    const auto r_rk4 = jnumcalc::solve_ode(rhs.expr, jnumcalc::EvalContext{}, {jnumcalc::OdeMethod::rk4, 0.0, 1.0, 1.0, 40});
    CHECK(r_rk4.ok());
    CHECK_NEAR(r_rk4.points[40].y, std::exp(-1.0), 1e-6);

    // Invalid config
    const auto bad = jnumcalc::solve_ode(rhs.expr, jnumcalc::EvalContext{}, {jnumcalc::OdeMethod::rk4, 1.0, 1.0, 1.0, 10});
    CHECK(bad.status == jnumcalc::OdeStatus::invalid_config);
}

} // namespace

int main(int argc, char** argv) {
    const bool print_report = (argc > 1 && std::strcmp(argv[1], "--report") == 0);

    test_exponential_ode(print_report);
    test_gaussian_decay_ode();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
