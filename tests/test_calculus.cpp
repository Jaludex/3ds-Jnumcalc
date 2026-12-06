#include "core/calculus.hpp"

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

constexpr double kPi = 3.14159265358979323846;

// ---- Test cases ----

void test_sin_integral_all_methods(bool print_report) {
    const auto fn = jnumcalc::compile_expr("sin(x)");
    CHECK(fn.ok());
    const jnumcalc::EvalContext ctx{};

    const auto trap = jnumcalc::integrate(fn.expr, ctx, {jnumcalc::IntMethod::trapezoidal, 0.0, kPi, 24});
    const auto s13 = jnumcalc::integrate(fn.expr, ctx, {jnumcalc::IntMethod::simpson_13, 0.0, kPi, 12});
    const auto s38 = jnumcalc::integrate(fn.expr, ctx, {jnumcalc::IntMethod::simpson_38, 0.0, kPi, 12});
    const auto romb = jnumcalc::integrate(fn.expr, ctx, {jnumcalc::IntMethod::romberg, 0.0, kPi, 5});
    const auto gauss = jnumcalc::integrate(fn.expr, ctx, {jnumcalc::IntMethod::gauss_legendre, 0.0, kPi, 5});

    CHECK(trap.ok() && s13.ok() && s38.ok() && romb.ok() && gauss.ok());
    CHECK_NEAR(trap.value, 2.0, 3e-3);
    CHECK_NEAR(s13.value, 2.0, 1e-4);
    CHECK_NEAR(s38.value, 2.0, 2e-4);
    CHECK_NEAR(romb.value, 2.0, 1e-8);
    CHECK_NEAR(gauss.value, 2.0, 1e-6);

    if (print_report) {
        std::printf("Method         | int_0^pi sin(x) | |err|\n");
        std::printf("---------------+-----------------+---------\n");
        std::printf("Trapezoidal(24)| %.12f  | %.2e\n", trap.value, std::fabs(trap.value - 2.0));
        std::printf("Simpson1/3(12) | %.12f  | %.2e\n", s13.value, std::fabs(s13.value - 2.0));
        std::printf("Simpson3/8(12) | %.12f  | %.2e\n", s38.value, std::fabs(s38.value - 2.0));
        std::printf("Romberg(5)     | %.12f  | %.2e\n", romb.value, std::fabs(romb.value - 2.0));
        std::printf("Gauss(5-pt)    | %.12f  | %.2e\n", gauss.value, std::fabs(gauss.value - 2.0));
    }
}

void test_gauss_exact_polynomial_and_errors() {
    // int_0^2 (x^5 - 3x^2 + 1) dx = [x^6/6 - x^3 + x]_0^2 = 64/6 - 8 + 2 = 14/3
    const auto poly = jnumcalc::compile_expr("x^5 - 3*x^2 + 1");
    CHECK(poly.ok());
    const double exact = 14.0 / 3.0;

    const auto g3 = jnumcalc::integrate(poly.expr, jnumcalc::EvalContext{}, {jnumcalc::IntMethod::gauss_legendre, 0.0, 2.0, 3});
    const auto g5 = jnumcalc::integrate(poly.expr, jnumcalc::EvalContext{}, {jnumcalc::IntMethod::gauss_legendre, 0.0, 2.0, 5});
    CHECK(g3.ok() && g5.ok());
    CHECK_NEAR(g3.value, exact, 1e-12);
    CHECK_NEAR(g5.value, exact, 1e-12);

    // Invalid subdivisions
    const auto bad_s13 = jnumcalc::integrate(poly.expr, jnumcalc::EvalContext{}, {jnumcalc::IntMethod::simpson_13, 0.0, 2.0, 3});
    const auto bad_s38 = jnumcalc::integrate(poly.expr, jnumcalc::EvalContext{}, {jnumcalc::IntMethod::simpson_38, 0.0, 2.0, 4});
    CHECK(bad_s13.status == jnumcalc::CalcStatus::invalid_subdivisions);
    CHECK(bad_s38.status == jnumcalc::CalcStatus::invalid_subdivisions);
}

void test_differentiation(bool print_report) {
    const auto fn = jnumcalc::compile_expr("sin(x)");
    CHECK(fn.ok());
    const auto d = jnumcalc::differentiate(fn.expr, jnumcalc::EvalContext{}, 1.0, 1e-4);
    CHECK(d.ok());
    CHECK_NEAR(d.central, std::cos(1.0), 1e-8);
    CHECK_NEAR(d.forward, std::cos(1.0), 1e-4);
    CHECK_NEAR(d.backward, std::cos(1.0), 1e-4);
    CHECK_NEAR(d.second, -std::sin(1.0), 1e-5);

    if (print_report) {
        std::printf("d/dx sin(1.0)  = %.12f (cos(1)=%.12f)\n", d.central, std::cos(1.0));
        std::printf("d2/dx2 sin(1.0)= %.12f (-sin(1)=%.12f)\n", d.second, -std::sin(1.0));
    }
}

} // namespace

int main(int argc, char** argv) {
    const bool print_report = (argc > 1 && std::strcmp(argv[1], "--report") == 0);

    test_sin_integral_all_methods(print_report);
    test_gauss_exact_polynomial_and_errors();
    test_differentiation(print_report);

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
