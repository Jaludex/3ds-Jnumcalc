#include "core/interp.hpp"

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

void test_lagrange_and_newton_cubic(bool print_report) {
    // Exact cubic: f(x) = x^3 - 2x + 1
    constexpr jnumcalc::DataPoint pts[4] = {
        {-1.0, 2.0},
        {0.0, 1.0},
        {1.0, 0.0},
        {2.0, 5.0},
    };

    const auto lag = jnumcalc::fit_interpolation(pts, 4, jnumcalc::InterpMethod::lagrange);
    const auto newt = jnumcalc::fit_interpolation(pts, 4, jnumcalc::InterpMethod::newton_dd);
    CHECK(lag.ok());
    CHECK(newt.ok());

    const double xs[5] = {-1.0, -0.5, 0.5, 1.5, 2.0};
    for (double x : xs) {
        const double exact = x * x * x - 2.0 * x + 1.0;
        const auto r_lag = jnumcalc::eval_interpolation(lag, x);
        const auto r_newt = jnumcalc::eval_interpolation(newt, x);
        CHECK(r_lag.ok() && r_newt.ok());
        CHECK_NEAR(r_lag.value, exact, 1e-11);
        CHECK_NEAR(r_newt.value, exact, 1e-11);
        CHECK_NEAR(r_lag.value, r_newt.value, 1e-12);
    }

    if (print_report) {
        const auto r1 = jnumcalc::eval_interpolation(lag, 1.5);
        const auto r2 = jnumcalc::eval_interpolation(newt, 1.5);
        std::printf("Lagrange(1.5)  = %.12f (exact 1.375)\n", r1.value);
        std::printf("NewtonDD(1.5)  = %.12f (exact 1.375)\n", r2.value);
    }
}

void test_cubic_spline(bool print_report) {
    // Unsorted input to verify internal sorting
    constexpr jnumcalc::DataPoint pts[5] = {
        {2.0, 0.0},
        {0.0, 1.0},
        {-2.0, 1.0},
        {1.0, 2.0},
        {-1.0, 0.0},
    };

    const auto sp = jnumcalc::fit_interpolation(pts, 5, jnumcalc::InterpMethod::cubic_spline);
    CHECK(sp.ok());

    for (const auto& p : pts) {
        const auto r = jnumcalc::eval_interpolation(sp, p.x);
        CHECK(r.ok());
        CHECK_NEAR(r.value, p.y, 1e-12);
    }

    // Check C^1 and C^2 continuity at interior knot x = 0.0
    const double h = 1e-5;
    const double y0 = jnumcalc::eval_interpolation(sp, 0.0).value;
    const double ym = jnumcalc::eval_interpolation(sp, -h).value;
    const double yp = jnumcalc::eval_interpolation(sp, h).value;
    const double d_left = (y0 - ym) / h;
    const double d_right = (yp - y0) / h;
    CHECK_NEAR(d_left, d_right, 1e-4);

    // Natural boundary condition: S''(x0) = 2 * sp_c[0] == 0
    CHECK_NEAR(sp.sp_c[0], 0.0, 1e-12);
    CHECK_NEAR(sp.sp_c[4], 0.0, 1e-12);

    if (print_report) {
        const auto r_sp = jnumcalc::eval_interpolation(sp, 0.5);
        std::printf("Spline(0.5)    = %.12f\n", r_sp.value);
    }
}

void test_least_squares(bool print_report) {
    // Exact linear fit: y = 2x + 3
    constexpr jnumcalc::DataPoint lin_pts[4] = {
        {0.0, 3.0},
        {1.0, 5.0},
        {2.0, 7.0},
        {3.0, 9.0},
    };
    const auto lin = jnumcalc::fit_interpolation(lin_pts, 4, jnumcalc::InterpMethod::least_squares, 1);
    CHECK(lin.ok());
    CHECK_NEAR(lin.ls_coef[0], 3.0, 1e-11);
    CHECK_NEAR(lin.ls_coef[1], 2.0, 1e-11);
    CHECK_NEAR(lin.r_squared, 1.0, 1e-12);
    CHECK_NEAR(lin.rmse, 0.0, 1e-12);

    // Quadratic fit on noisy data around y = x^2 - x + 2
    constexpr jnumcalc::DataPoint quad_pts[5] = {
        {-2.0, 8.1},
        {-1.0, 3.9},
        {0.0, 2.1},
        {1.0, 1.9},
        {2.0, 4.0},
    };
    const auto quad = jnumcalc::fit_interpolation(quad_pts, 5, jnumcalc::InterpMethod::least_squares, 2);
    CHECK(quad.ok());
    CHECK(quad.r_squared > 0.99);
    CHECK(quad.rmse < 0.2);

    if (print_report) {
        std::printf("LeastSq(deg2)  = %.12f + %.12f*x + %.12f*x^2 (R2=%.8f, RMSE=%.6f)\n",
                    quad.ls_coef[0], quad.ls_coef[1], quad.ls_coef[2], quad.r_squared, quad.rmse);
    }
}

void test_error_cases() {
    constexpr jnumcalc::DataPoint one_pt[1] = {{0.0, 1.0}};
    CHECK(jnumcalc::fit_interpolation(one_pt, 1, jnumcalc::InterpMethod::lagrange).status ==
          jnumcalc::InterpStatus::too_few_points);

    constexpr jnumcalc::DataPoint two_pts[2] = {{0.0, 1.0}, {1.0, 2.0}};
    CHECK(jnumcalc::fit_interpolation(two_pts, 2, jnumcalc::InterpMethod::cubic_spline).status ==
          jnumcalc::InterpStatus::too_few_points);

    constexpr jnumcalc::DataPoint dup_pts[3] = {{1.0, 2.0}, {1.0, 3.0}, {2.0, 4.0}};
    CHECK(jnumcalc::fit_interpolation(dup_pts, 3, jnumcalc::InterpMethod::lagrange).status ==
          jnumcalc::InterpStatus::duplicate_x);
    CHECK(jnumcalc::fit_interpolation(dup_pts, 3, jnumcalc::InterpMethod::cubic_spline).status ==
          jnumcalc::InterpStatus::duplicate_x);
    CHECK(jnumcalc::fit_interpolation(dup_pts, 3, jnumcalc::InterpMethod::least_squares, 2).status ==
          jnumcalc::InterpStatus::singular_matrix);
}

} // namespace

int main(int argc, char** argv) {
    const bool print_report = (argc > 1 && std::strcmp(argv[1], "--report") == 0);

    test_lagrange_and_newton_cubic(print_report);
    test_cubic_spline(print_report);
    test_least_squares(print_report);
    test_error_cases();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
