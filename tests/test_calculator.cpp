#include "app/calculator.hpp"
#include "app/help.hpp"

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

void test_editing_and_cursor() {
    jnumcalc::CalculatorState state{};
    jnumcalc::insert_text(state, "2+4");
    CHECK(std::strcmp(state.input.data(), "2+4") == 0);
    CHECK(state.cursor == 3);

    jnumcalc::move_cursor_left(state);
    jnumcalc::insert_text(state, "3*");
    CHECK(std::strcmp(state.input.data(), "2+3*4") == 0);
    CHECK(state.cursor == 4);

    jnumcalc::backspace(state);
    CHECK(std::strcmp(state.input.data(), "2+34") == 0);
    CHECK(state.cursor == 3);

    jnumcalc::move_cursor_left(state);
    jnumcalc::move_cursor_left(state);
    jnumcalc::move_cursor_left(state);
    jnumcalc::backspace(state);
    CHECK(std::strcmp(state.input.data(), "2+34") == 0);

    jnumcalc::move_cursor_right(state);
    jnumcalc::insert_text(state, "0");
    CHECK(std::strcmp(state.input.data(), "20+34") == 0);

    jnumcalc::clear_input(state);
    CHECK(state.input_len == 0);
    CHECK(state.cursor == 0);
    CHECK(std::strcmp(state.input.data(), "") == 0);
}

void test_evaluation_and_post_eval_continuation() {
    jnumcalc::CalculatorState state{};
    jnumcalc::insert_text(state, "2+3*4");
    jnumcalc::evaluate_current(state);

    CHECK(state.last_error == jnumcalc::EvalError::none);
    CHECK(state.just_evaluated);
    CHECK(state.has_ans);
    CHECK_NEAR(state.last_ans, 14.0, 1e-12);
    CHECK(state.history_count == 1);

    // Operator after '=' continues with Ans
    jnumcalc::insert_text(state, "+6");
    CHECK(std::strcmp(state.input.data(), "Ans+6") == 0);
    jnumcalc::evaluate_current(state);
    CHECK_NEAR(state.last_ans, 20.0, 1e-12);
    CHECK(state.history_count == 2);

    // Digit after '=' starts fresh expression
    jnumcalc::insert_text(state, "7");
    CHECK(std::strcmp(state.input.data(), "7") == 0);
    jnumcalc::evaluate_current(state);
    CHECK_NEAR(state.last_ans, 7.0, 1e-12);
}

void test_error_preserves_input() {
    jnumcalc::CalculatorState state{};
    jnumcalc::insert_text(state, "1/0");
    jnumcalc::evaluate_current(state);

    CHECK(state.last_error == jnumcalc::EvalError::division_by_zero);
    CHECK(!state.just_evaluated);
    CHECK(std::strcmp(state.input.data(), "1/0") == 0);
    CHECK(state.history_count == 0);
}

void test_shift_and_degree_keys() {
    jnumcalc::CalculatorState state{};
    // Row 0 col 0 = 2nd, Row 0 col 1 = sin/asin, Row 2 col 4 = RAD/DEG
    jnumcalc::press_key(state, 0);
    CHECK(state.shift);
    jnumcalc::press_key(state, 1);
    CHECK(!state.shift);
    CHECK(std::strcmp(state.input.data(), "asin(") == 0);

    jnumcalc::insert_text(state, "0.5)");
    jnumcalc::press_key(state, 14);
    CHECK(state.degrees);
    CHECK(std::strcmp(jnumcalc::key_spec(14, state.shift, state.degrees).label, "DEG") == 0);

    jnumcalc::evaluate_current(state);
    CHECK(state.last_error == jnumcalc::EvalError::none);
    CHECK_NEAR(state.last_ans, 30.0, 1e-12);
}

void test_history_scroll_and_ring_cap() {
    jnumcalc::CalculatorState state{};
    for (int i = 1; i <= static_cast<int>(jnumcalc::kMaxHistory) + 3; ++i) {
        jnumcalc::clear_input(state);
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%d", i);
        jnumcalc::insert_text(state, buf);
        jnumcalc::evaluate_current(state);
    }

    CHECK(state.history_count == jnumcalc::kMaxHistory);
    CHECK_NEAR(state.history[0].result, 4.0, 1e-12);
    CHECK_NEAR(state.history[jnumcalc::kMaxHistory - 1].result, 35.0, 1e-12);

    jnumcalc::scroll_history_up(state, 4);
    CHECK(state.scroll_offset == 1);
    jnumcalc::scroll_history_down(state);
    CHECK(state.scroll_offset == 0);
    jnumcalc::scroll_history_down(state);
    CHECK(state.scroll_offset == 0);
}

void test_hit_testing_and_formatting() {
    const jnumcalc::Rect r0 = jnumcalc::key_rect(0);
    CHECK(jnumcalc::hit_test_key(r0.x + r0.w / 2, r0.y + r0.h / 2) == 0);

    const jnumcalc::Rect r_eq = jnumcalc::key_rect(jnumcalc::kKeypadCount - 1);
    CHECK(jnumcalc::hit_test_key(r_eq.x + 1, r_eq.y + 1) == static_cast<int>(jnumcalc::kKeypadCount - 1));
    CHECK(jnumcalc::hit_test_key(0, 0) == -1);
    CHECK(jnumcalc::hit_test_key(319, 239) == -1);

    char buf[32];
    jnumcalc::format_number(-0.0, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "0") == 0);
}

void test_fraction_formatting_and_logb_key() {
    const auto f1 = jnumcalc::to_fraction(0.5);
    CHECK(f1.valid && f1.num == 1 && f1.den == 2);

    const auto f2 = jnumcalc::to_fraction(1.0 / 3.0);
    CHECK(f2.valid && f2.num == 1 && f2.den == 3);

    const auto f3 = jnumcalc::to_fraction(-2.25);
    CHECK(f3.valid && f3.num == -9 && f3.den == 4);

    const auto f4 = jnumcalc::to_fraction(0.0);
    CHECK(f4.valid && f4.num == 0 && f4.den == 1);

    const auto f5 = jnumcalc::to_fraction(5.0);
    CHECK(f5.valid && f5.num == 5 && f5.den == 1);

    CHECK(!jnumcalc::to_fraction(3.14159265358979323846).valid);
    CHECK(!jnumcalc::to_fraction(std::sqrt(2.0)).valid);

    char buf[48];
    jnumcalc::format_result(1.0 / 3.0, true, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "1/3") == 0);
    jnumcalc::format_result(1.0 / 3.0, false, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "0.3333333333") == 0);

    jnumcalc::CalculatorState state{};
    CHECK(state.prefer_fraction);
    jnumcalc::toggle_fraction_mode(state);
    CHECK(!state.prefer_fraction);
    CHECK(jnumcalc::kFracToggleRect.contains(jnumcalc::kFracToggleRect.x + 4, jnumcalc::kFracToggleRect.y + 4));

    // 2nd + log (index 0 then 5) inserts logb(
    jnumcalc::press_key(state, 0);
    jnumcalc::press_key(state, 5);
    CHECK(!state.shift);
    CHECK(std::strcmp(state.input.data(), "logb(") == 0);
    jnumcalc::insert_text(state, "2,8)");
    jnumcalc::evaluate_current(state);
    CHECK(state.last_error == jnumcalc::EvalError::none);
    CHECK_NEAR(state.last_ans, 3.0, 1e-12);
    CHECK(std::strstr(jnumcalc::kHelpPages[jnumcalc::kHelpPageCount - 1].lines[0], JNUMCALC_VERSION) != nullptr);
}

} // namespace

int main() {
    test_editing_and_cursor();
    test_evaluation_and_post_eval_continuation();
    test_error_preserves_input();
    test_shift_and_degree_keys();
    test_history_scroll_and_ring_cap();
    test_hit_testing_and_formatting();
    test_fraction_formatting_and_logb_key();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d check(s) failed.\n", g_failures);
        return 1;
    }
    return 0;
}
