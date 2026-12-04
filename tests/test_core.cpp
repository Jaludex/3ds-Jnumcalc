#include "core/eval.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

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

void test_safe_divide() {
    const auto ok = jnumcalc::safe_divide(7.0, 2.0);
    CHECK(ok.ok());
    CHECK_NEAR(ok.value, 3.5, 1e-12);

    const auto div_zero = jnumcalc::safe_divide(1.0, 0.0);
    CHECK(!div_zero.ok());
    CHECK(div_zero.error == jnumcalc::EvalError::division_by_zero);

    const auto nan_input = jnumcalc::safe_divide(std::numeric_limits<double>::quiet_NaN(), 2.0);
    CHECK(!nan_input.ok());
    CHECK(nan_input.error == jnumcalc::EvalError::invalid_argument);

    const auto overflow = jnumcalc::safe_divide(std::numeric_limits<double>::max(), 1e-308);
    CHECK(!overflow.ok());
    CHECK(overflow.error == jnumcalc::EvalError::non_finite);
}

void test_evaluate_quadratic() {
    const auto res = jnumcalc::evaluate_quadratic(1.0, -3.0, 2.0, 2.5);
    CHECK(res.ok());
    CHECK_NEAR(res.value, 0.75, 1e-12);

    const auto root = jnumcalc::evaluate_quadratic(1.0, -3.0, 2.0, 2.0);
    CHECK(root.ok());
    CHECK_NEAR(root.value, 0.0, 1e-12);

    const auto inf_input = jnumcalc::evaluate_quadratic(1.0, 0.0, 0.0, std::numeric_limits<double>::infinity());
    CHECK(!inf_input.ok());
    CHECK(inf_input.error == jnumcalc::EvalError::invalid_argument);
}

} // namespace

int main() {
    test_safe_divide();
    test_evaluate_quadratic();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
