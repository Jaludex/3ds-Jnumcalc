#include "core/linalg.hpp"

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

void test_diagonally_dominant_all_methods(bool print_report) {
    jnumcalc::LinearSystem sys{};
    sys.n = 3;
    sys.a[0][0] = 4.0;  sys.a[0][1] = -1.0; sys.a[0][2] = 0.0;  sys.b[0] = 3.0;
    sys.a[1][0] = -1.0; sys.a[1][1] = 4.0;  sys.a[1][2] = -1.0; sys.b[1] = 2.0;
    sys.a[2][0] = 0.0;  sys.a[2][1] = -1.0; sys.a[2][2] = 4.0;  sys.b[2] = 3.0;

    const auto r_gauss = jnumcalc::solve_linear(sys, {jnumcalc::LinearMethod::gaussian, 1e-8, 64});
    const auto r_lu = jnumcalc::solve_linear(sys, {jnumcalc::LinearMethod::lu, 1e-8, 64});
    const auto r_jac = jnumcalc::solve_linear(sys, {jnumcalc::LinearMethod::jacobi, 1e-8, 64});
    const auto r_gs = jnumcalc::solve_linear(sys, {jnumcalc::LinearMethod::gauss_seidel, 1e-8, 64});

    CHECK(r_gauss.ok() && r_lu.ok() && r_jac.ok() && r_gs.ok());
    CHECK(r_gs.iterations <= r_jac.iterations);

    for (std::size_t i = 0; i < 3; ++i) {
        CHECK_NEAR(r_gauss.x[i], 1.0, 1e-12);
        CHECK_NEAR(r_lu.x[i], 1.0, 1e-12);
        CHECK_NEAR(r_jac.x[i], 1.0, 1e-7);
        CHECK_NEAR(r_gs.x[i], 1.0, 1e-7);
    }

    if (print_report) {
        std::printf("Method       | x1           | x2           | x3           | ||Ax-b|| | Iters\n");
        std::printf("-------------+--------------+--------------+--------------+----------+------\n");
        auto row = [](const char* name, const jnumcalc::LinearResult& r) {
            std::printf("%-12s | %.10f | %.10f | %.10f | %.2e | %zu\n",
                        name, r.x[0], r.x[1], r.x[2], r.residual_norm, r.iterations);
        };
        row("Gaussian", r_gauss);
        row("LU (PA=LU)", r_lu);
        row("Jacobi", r_jac);
        row("Gauss-Seidel", r_gs);
    }
}

void test_pivoting_and_errors() {
    // Requires partial pivoting (a[0][0] == 0)
    jnumcalc::LinearSystem piv{};
    piv.n = 3;
    piv.a[0][0] = 0.0; piv.a[0][1] = 2.0; piv.a[0][2] = 1.0; piv.b[0] = 4.0;
    piv.a[1][0] = 1.0; piv.a[1][1] = -2.0; piv.a[1][2] = -3.0; piv.b[1] = -6.0;
    piv.a[2][0] = 3.0; piv.a[2][1] = 2.0; piv.a[2][2] = 1.0; piv.b[2] = 7.0;

    const auto rg = jnumcalc::solve_linear(piv, {jnumcalc::LinearMethod::gaussian});
    const auto rlu = jnumcalc::solve_linear(piv, {jnumcalc::LinearMethod::lu});
    CHECK(rg.ok() && rlu.ok());
    CHECK(rg.residual_norm < 1e-12);
    CHECK(rlu.residual_norm < 1e-12);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK_NEAR(rg.x[i], rlu.x[i], 1e-11);
    }

    // Jacobi rejects zero on diagonal
    const auto rj = jnumcalc::solve_linear(piv, {jnumcalc::LinearMethod::jacobi});
    CHECK(rj.status == jnumcalc::LinearStatus::zero_diagonal);

    // Singular matrix
    jnumcalc::LinearSystem sing{};
    sing.n = 2;
    sing.a[0][0] = 1.0; sing.a[0][1] = 2.0; sing.b[0] = 3.0;
    sing.a[1][0] = 2.0; sing.a[1][1] = 4.0; sing.b[1] = 6.0;
    CHECK(jnumcalc::solve_linear(sing, {jnumcalc::LinearMethod::gaussian}).status ==
          jnumcalc::LinearStatus::singular_matrix);
    CHECK(jnumcalc::solve_linear(sing, {jnumcalc::LinearMethod::lu}).status ==
          jnumcalc::LinearStatus::singular_matrix);
}

} // namespace

int main(int argc, char** argv) {
    const bool print_report = (argc > 1 && std::strcmp(argv[1], "--report") == 0);

    test_diagonally_dominant_all_methods(print_report);
    test_pivoting_and_errors();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
