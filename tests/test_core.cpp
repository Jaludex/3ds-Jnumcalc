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

// ---- Test helpers ----

void expect_ok(std::string_view expr, double expected, const jnumcalc::EvalContext& ctx = {}, double eps = 1e-12) {
    const auto res = jnumcalc::evaluate_expression(expr, ctx);
    CHECK(res.ok());
    if (res.ok()) {
        CHECK_NEAR(res.value, expected, eps);
    }
}

void expect_compile_err(std::string_view expr, jnumcalc::EvalError expected_err) {
    const auto res = jnumcalc::compile_expr(expr);
    CHECK(!res.ok());
    CHECK(res.error == expected_err);
}

void expect_eval_err(std::string_view expr, jnumcalc::EvalError expected_err, const jnumcalc::EvalContext& ctx = {}) {
    const auto res = jnumcalc::evaluate_expression(expr, ctx);
    CHECK(!res.ok());
    CHECK(res.error == expected_err);
}

// ---- Test cases ----

void test_precedence_and_associativity() {
    expect_ok("2 + 3 * 4", 14.0);
    expect_ok("(2 + 3) * 4", 20.0);
    expect_ok("2^3^2", 512.0);
    expect_ok("2^-3", 0.125);
    expect_ok("--5", 5.0);
    expect_ok("+3 + 4", 7.0);

    jnumcalc::EvalContext ctx{};
    ctx.x = 2.0;
    expect_ok("-x^2", -4.0, ctx);
    expect_ok("(-x)^2", 4.0, ctx);
}

void test_numbers_and_scientific_notation() {
    expect_ok(".5 + 1.5e2", 150.5);
    expect_ok("2.5E-2", 0.025);
    expect_ok("1e+3 - 250", 750.0);
}

void test_implicit_multiplication() {
    jnumcalc::EvalContext ctx{};
    ctx.x = 3.0;
    ctx.set_param('a', 2.0);
    ctx.set_param('b', -4.0);
    ctx.set_param('c', 5.0);

    expect_ok("2x", 6.0, ctx);
    expect_ok("2(x + 1)", 8.0, ctx);
    expect_ok("(x + 1)(x - 1)", 8.0, ctx);
    expect_ok("2pi", 2.0 * 3.14159265358979323846);
    expect_ok("2sin(pi/2)", 2.0);
    expect_ok("a x^2 + b x + c", 11.0, ctx);
}

void test_functions_and_factorial() {
    expect_ok("sin(0)", 0.0);
    expect_ok("cos(0)", 1.0);
    expect_ok("tan(pi / 4)", 1.0);
    expect_ok("asin(1)", 3.14159265358979323846 / 2.0);
    expect_ok("acos(1)", 0.0);
    expect_ok("atan(1)", 3.14159265358979323846 / 4.0);
    expect_ok("ln(e)", 1.0);
    expect_ok("log(1000)", 3.0);
    expect_ok("log10(100)", 2.0);
    expect_ok("logb(2, 8)", 3.0);
    expect_ok("logb(10, 1000)", 3.0);
    expect_ok("logb(4, 2)", 0.5);
    expect_ok("exp(1)", 2.71828182845904523536);
    expect_ok("sqrt(81)", 9.0);
    expect_ok("abs(-42.5)", 42.5);
    expect_ok("floor(3.9)", 3.0);
    expect_ok("ceil(3.1)", 4.0);
    expect_ok("pow(2, 10)", 1024.0);
    expect_ok("0!", 1.0);
    expect_ok("5!", 120.0);
    expect_ok("-3!", -6.0);
    expect_ok("2^3!", 64.0);
}

void test_degree_mode_and_context_reuse() {
    jnumcalc::EvalContext deg_ctx{};
    deg_ctx.degrees = true;
    expect_ok("sin(30)", 0.5, deg_ctx);
    expect_ok("cos(60)", 0.5, deg_ctx);
    expect_ok("asin(0.5)", 30.0, deg_ctx);
    expect_ok("acos(0.5)", 60.0, deg_ctx);
    expect_ok("atan(1)", 45.0, deg_ctx);

    jnumcalc::EvalContext ans_ctx{};
    ans_ctx.ans = 12.0;
    expect_ok("Ans / 3 + 1", 5.0, ans_ctx);

    const auto compiled = jnumcalc::compile_expr("a*sin(b*x) + c");
    CHECK(compiled.ok());

    jnumcalc::EvalContext ctx1{};
    ctx1.set_param('a', 2.0);
    ctx1.set_param('b', 1.0);
    ctx1.set_param('c', 3.0);
    ctx1.x = 3.14159265358979323846 / 2.0;
    const auto r1 = jnumcalc::evaluate(compiled.expr, ctx1);
    CHECK(r1.ok());
    CHECK_NEAR(r1.value, 5.0, 1e-12);

    jnumcalc::EvalContext ctx2 = ctx1;
    ctx2.set_param('a', -4.0);
    ctx2.set_param('c', 1.0);
    const auto r2 = jnumcalc::evaluate(compiled.expr, ctx2);
    CHECK(r2.ok());
    CHECK_NEAR(r2.value, -3.0, 1e-12);
}

void test_errors() {
    expect_compile_err("", jnumcalc::EvalError::empty_expression);
    expect_compile_err("   ", jnumcalc::EvalError::empty_expression);
    expect_compile_err("1 +", jnumcalc::EvalError::syntax_error);
    expect_compile_err("(1 + 2", jnumcalc::EvalError::mismatched_parens);
    expect_compile_err("1 + 2)", jnumcalc::EvalError::mismatched_parens);
    expect_compile_err("()", jnumcalc::EvalError::syntax_error);
    expect_compile_err("foo(1)", jnumcalc::EvalError::unknown_identifier);
    expect_compile_err("pow(2)", jnumcalc::EvalError::wrong_arg_count);
    expect_compile_err("sin()", jnumcalc::EvalError::wrong_arg_count);
    expect_compile_err("sin(1, 2)", jnumcalc::EvalError::wrong_arg_count);
    expect_compile_err("logb(2)", jnumcalc::EvalError::wrong_arg_count);

    expect_eval_err("k + 1", jnumcalc::EvalError::unknown_variable);
    expect_eval_err("1 / 0", jnumcalc::EvalError::division_by_zero);
    expect_eval_err("sqrt(-1)", jnumcalc::EvalError::domain_error);
    expect_eval_err("ln(0)", jnumcalc::EvalError::domain_error);
    expect_eval_err("log10(-5)", jnumcalc::EvalError::domain_error);
    expect_eval_err("logb(1, 5)", jnumcalc::EvalError::domain_error);
    expect_eval_err("logb(0, 5)", jnumcalc::EvalError::domain_error);
    expect_eval_err("logb(-2, 4)", jnumcalc::EvalError::domain_error);
    expect_eval_err("logb(2, 0)", jnumcalc::EvalError::domain_error);
    expect_eval_err("logb(2, -1)", jnumcalc::EvalError::domain_error);
    expect_eval_err("asin(1.5)", jnumcalc::EvalError::domain_error);
    expect_eval_err("(-2)!", jnumcalc::EvalError::domain_error);
    expect_eval_err("2.5!", jnumcalc::EvalError::domain_error);
    expect_eval_err("171!", jnumcalc::EvalError::non_finite);
    expect_eval_err("(-2)^0.5", jnumcalc::EvalError::domain_error);
    expect_eval_err("1e308 * 10", jnumcalc::EvalError::non_finite);
}

} // namespace

int main() {
    test_precedence_and_associativity();
    test_numbers_and_scientific_notation();
    test_implicit_multiplication();
    test_functions_and_factorial();
    test_degree_mode_and_context_reuse();
    test_errors();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
