#include "app/calculator.hpp"

#include <cmath>
#include <cstdio>

namespace jnumcalc {

namespace {

// ---- Keypad layout table ----

constexpr int kPadX0 = 4;
constexpr int kPadY0 = 28;
constexpr int kKeyW = 60;
constexpr int kKeyH = 28;
constexpr int kGapX = 3;
constexpr int kGapY = 2;

constexpr KeySpec kNormalKeys[kKeypadCount] = {
    // Row 0
    {"2nd", "", KeyAction::toggle_shift, KeyStyle::toggle, false},
    {"sin", "sin(", KeyAction::insert, KeyStyle::func, false},
    {"cos", "cos(", KeyAction::insert, KeyStyle::func, false},
    {"tan", "tan(", KeyAction::insert, KeyStyle::func, false},
    {"ln", "ln(", KeyAction::insert, KeyStyle::func, false},
    // Row 1
    {"log", "log(", KeyAction::insert, KeyStyle::func, false},
    {"sqrt", "sqrt(", KeyAction::insert, KeyStyle::func, false},
    {"^", "^", KeyAction::insert, KeyStyle::op, false},
    {"(", "(", KeyAction::insert, KeyStyle::func, false},
    {")", ")", KeyAction::insert, KeyStyle::func, false},
    // Row 2
    {"pi", "pi", KeyAction::insert, KeyStyle::func, false},
    {"e", "e", KeyAction::insert, KeyStyle::func, false},
    {"<-", "", KeyAction::cursor_left, KeyStyle::action, false},
    {"->", "", KeyAction::cursor_right, KeyStyle::action, false},
    {"RAD", "", KeyAction::toggle_angle, KeyStyle::toggle, false},
    // Row 3
    {"7", "7", KeyAction::insert, KeyStyle::number, false},
    {"8", "8", KeyAction::insert, KeyStyle::number, false},
    {"9", "9", KeyAction::insert, KeyStyle::number, false},
    {"DEL", "", KeyAction::backspace, KeyStyle::action, false},
    {"AC", "", KeyAction::clear, KeyStyle::action, false},
    // Row 4
    {"4", "4", KeyAction::insert, KeyStyle::number, false},
    {"5", "5", KeyAction::insert, KeyStyle::number, false},
    {"6", "6", KeyAction::insert, KeyStyle::number, false},
    {"*", "*", KeyAction::insert, KeyStyle::op, false},
    {"/", "/", KeyAction::insert, KeyStyle::op, false},
    // Row 5
    {"1", "1", KeyAction::insert, KeyStyle::number, false},
    {"2", "2", KeyAction::insert, KeyStyle::number, false},
    {"3", "3", KeyAction::insert, KeyStyle::number, false},
    {"+", "+", KeyAction::insert, KeyStyle::op, false},
    {"-", "-", KeyAction::insert, KeyStyle::op, false},
    // Row 6
    {"0", "0", KeyAction::insert, KeyStyle::number, false},
    {".", ".", KeyAction::insert, KeyStyle::number, false},
    {"EXP", "E", KeyAction::insert, KeyStyle::func, false},
    {"Ans", "Ans", KeyAction::insert, KeyStyle::func, false},
    {"=", "", KeyAction::evaluate, KeyStyle::accent, false},
};

constexpr KeySpec kShiftKeys[kKeypadCount] = {
    // Row 0
    {"2nd", "", KeyAction::toggle_shift, KeyStyle::toggle, false},
    {"asin", "asin(", KeyAction::insert, KeyStyle::func, true},
    {"acos", "acos(", KeyAction::insert, KeyStyle::func, true},
    {"atan", "atan(", KeyAction::insert, KeyStyle::func, true},
    {"exp", "exp(", KeyAction::insert, KeyStyle::func, true},
    // Row 1
    {"log_a", "logb(", KeyAction::insert, KeyStyle::func, true},
    {"abs", "abs(", KeyAction::insert, KeyStyle::func, true},
    {"x^2", "^2", KeyAction::insert, KeyStyle::func, true},
    {",", ",", KeyAction::insert, KeyStyle::func, true},
    {"!", "!", KeyAction::insert, KeyStyle::func, true},
    // Row 2
    {"flr", "floor(", KeyAction::insert, KeyStyle::func, true},
    {"ceil", "ceil(", KeyAction::insert, KeyStyle::func, true},
    {"<-", "", KeyAction::cursor_left, KeyStyle::action, false},
    {"->", "", KeyAction::cursor_right, KeyStyle::action, false},
    {"RAD", "", KeyAction::toggle_angle, KeyStyle::toggle, false},
    // Row 3..6 match normal layout
    {"7", "7", KeyAction::insert, KeyStyle::number, false},
    {"8", "8", KeyAction::insert, KeyStyle::number, false},
    {"9", "9", KeyAction::insert, KeyStyle::number, false},
    {"DEL", "", KeyAction::backspace, KeyStyle::action, false},
    {"AC", "", KeyAction::clear, KeyStyle::action, false},
    {"4", "4", KeyAction::insert, KeyStyle::number, false},
    {"5", "5", KeyAction::insert, KeyStyle::number, false},
    {"6", "6", KeyAction::insert, KeyStyle::number, false},
    {"*", "*", KeyAction::insert, KeyStyle::op, false},
    {"/", "/", KeyAction::insert, KeyStyle::op, false},
    {"1", "1", KeyAction::insert, KeyStyle::number, false},
    {"2", "2", KeyAction::insert, KeyStyle::number, false},
    {"3", "3", KeyAction::insert, KeyStyle::number, false},
    {"+", "+", KeyAction::insert, KeyStyle::op, false},
    {"-", "-", KeyAction::insert, KeyStyle::op, false},
    {"0", "0", KeyAction::insert, KeyStyle::number, false},
    {".", ".", KeyAction::insert, KeyStyle::number, false},
    {"EXP", "E", KeyAction::insert, KeyStyle::func, false},
    {"Ans", "Ans", KeyAction::insert, KeyStyle::func, false},
    {"=", "", KeyAction::evaluate, KeyStyle::accent, false},
};

constexpr KeySpec kDegAngleKey{"DEG", "", KeyAction::toggle_angle, KeyStyle::toggle, false};

constexpr std::size_t kAngleKeyIndex = 14;

constexpr bool is_continuation_op(char ch) noexcept {
    return ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '^' || ch == '!';
}

void insert_raw(CalculatorState& state, std::string_view text) noexcept {
    if (text.empty() || state.input_len >= kMaxInputLen) {
        return;
    }
    const std::size_t avail = kMaxInputLen - state.input_len;
    const std::size_t count = (text.size() < avail) ? text.size() : avail;
    if (count == 0) {
        return;
    }

    for (std::size_t i = state.input_len; i > state.cursor; --i) {
        state.input[i + count - 1] = state.input[i - 1];
    }
    for (std::size_t i = 0; i < count; ++i) {
        state.input[state.cursor + i] = text[i];
    }
    state.input_len += count;
    state.cursor += count;
    state.input[state.input_len] = '\0';
}

void push_history(CalculatorState& state, double result) noexcept {
    if (state.history_count == kMaxHistory) {
        for (std::size_t i = 1; i < kMaxHistory; ++i) {
            state.history[i - 1] = state.history[i];
        }
        state.history_count = kMaxHistory - 1;
    }

    HistoryEntry& entry = state.history[state.history_count++];
    for (std::size_t i = 0; i < state.input_len; ++i) {
        entry.expr[i] = state.input[i];
    }
    entry.expr[state.input_len] = '\0';
    entry.result = result;
    entry.degrees = state.degrees;
}

} // namespace

// ---- Keypad API ----

Rect key_rect(std::size_t index) noexcept {
    if (index >= kKeypadCount) {
        return Rect{};
    }
    const int row = static_cast<int>(index / kKeypadCols);
    const int col = static_cast<int>(index % kKeypadCols);
    return Rect{
        kPadX0 + col * (kKeyW + kGapX),
        kPadY0 + row * (kKeyH + kGapY),
        kKeyW,
        kKeyH,
    };
}

const KeySpec& key_spec(std::size_t index, bool shift, bool degrees) noexcept {
    const std::size_t safe_index = (index < kKeypadCount) ? index : 0;
    if (safe_index == kAngleKeyIndex && degrees) {
        return kDegAngleKey;
    }
    return shift ? kShiftKeys[safe_index] : kNormalKeys[safe_index];
}

int hit_test_key(int touch_x, int touch_y) noexcept {
    for (std::size_t i = 0; i < kKeypadCount; ++i) {
        if (key_rect(i).contains(touch_x, touch_y)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void press_key(CalculatorState& state, std::size_t key_index) noexcept {
    if (key_index >= kKeypadCount) {
        return;
    }
    const KeySpec& spec = key_spec(key_index, state.shift, state.degrees);
    switch (spec.action) {
    case KeyAction::insert:
        insert_text(state, spec.insert_text);
        if (spec.auto_unshift) {
            state.shift = false;
        }
        break;
    case KeyAction::evaluate:
        evaluate_current(state);
        break;
    case KeyAction::backspace:
        backspace(state);
        break;
    case KeyAction::clear:
        clear_input(state);
        break;
    case KeyAction::cursor_left:
        move_cursor_left(state);
        break;
    case KeyAction::cursor_right:
        move_cursor_right(state);
        break;
    case KeyAction::toggle_shift:
        state.shift = !state.shift;
        break;
    case KeyAction::toggle_angle:
        state.degrees = !state.degrees;
        break;
    }
}

// ---- Editor & evaluation API ----

void insert_text(CalculatorState& state, std::string_view text) noexcept {
    if (text.empty()) {
        return;
    }
    if (state.just_evaluated) {
        const bool continue_with_ans = state.has_ans && is_continuation_op(text[0]);
        clear_input(state);
        if (continue_with_ans) {
            insert_raw(state, "Ans");
        }
    }
    state.just_evaluated = false;
    state.last_error = EvalError::none;
    insert_raw(state, text);
}

void backspace(CalculatorState& state) noexcept {
    state.just_evaluated = false;
    state.last_error = EvalError::none;
    if (state.cursor == 0 || state.input_len == 0) {
        return;
    }
    for (std::size_t i = state.cursor; i < state.input_len; ++i) {
        state.input[i - 1] = state.input[i];
    }
    --state.cursor;
    --state.input_len;
    state.input[state.input_len] = '\0';
}

void clear_input(CalculatorState& state) noexcept {
    state.input_len = 0;
    state.cursor = 0;
    state.input[0] = '\0';
    state.just_evaluated = false;
    state.last_error = EvalError::none;
    state.last_error_pos = 0;
}

void move_cursor_left(CalculatorState& state) noexcept {
    state.just_evaluated = false;
    if (state.cursor > 0) {
        --state.cursor;
    }
}

void move_cursor_right(CalculatorState& state) noexcept {
    state.just_evaluated = false;
    if (state.cursor < state.input_len) {
        ++state.cursor;
    }
}

void evaluate_current(CalculatorState& state) noexcept {
    const std::string_view expr{state.input.data(), state.input_len};
    const CompileResult compiled = compile_expr(expr);
    if (!compiled.ok()) {
        state.last_error = compiled.error;
        state.last_error_pos = compiled.error_pos;
        state.just_evaluated = false;
        return;
    }

    EvalContext ctx{};
    ctx.ans = state.last_ans;
    ctx.degrees = state.degrees;
    const EvalResult res = evaluate(compiled.expr, ctx);
    if (!res.ok()) {
        state.last_error = res.error;
        state.last_error_pos = 0;
        state.just_evaluated = false;
        return;
    }

    push_history(state, res.value);
    state.last_ans = res.value;
    state.has_ans = true;
    state.just_evaluated = true;
    state.scroll_offset = 0;
    state.last_error = EvalError::none;
    state.last_error_pos = 0;
}

// ---- History & formatting helpers ----

void scroll_history_up(CalculatorState& state, std::size_t visible_rows) noexcept {
    if (state.history_count <= visible_rows) {
        state.scroll_offset = 0;
        return;
    }
    const std::size_t max_offset = state.history_count - visible_rows;
    if (state.scroll_offset < max_offset) {
        ++state.scroll_offset;
    }
}

void scroll_history_down(CalculatorState& state) noexcept {
    if (state.scroll_offset > 0) {
        --state.scroll_offset;
    }
}

void toggle_fraction_mode(CalculatorState& state) noexcept {
    state.prefer_fraction = !state.prefer_fraction;
}

const char* error_message(EvalError err) noexcept {
    switch (err) {
    case EvalError::none:
        return "";
    case EvalError::empty_expression:
        return "Empty expression";
    case EvalError::syntax_error:
        return "Syntax error";
    case EvalError::mismatched_parens:
        return "Mismatched parentheses";
    case EvalError::unknown_identifier:
        return "Unknown identifier";
    case EvalError::unknown_variable:
        return "Undefined variable";
    case EvalError::wrong_arg_count:
        return "Wrong argument count";
    case EvalError::division_by_zero:
        return "Division by zero";
    case EvalError::domain_error:
        return "Math domain error";
    case EvalError::non_finite:
        return "Result overflow";
    case EvalError::expression_too_long:
        return "Expression too long";
    case EvalError::stack_overflow:
        return "Stack overflow";
    }
    return "Unknown error";
}

Fraction to_fraction(double value, std::int64_t max_den, double tol) noexcept {
    if (!std::isfinite(value) || max_den < 1 || std::fabs(value) > 1e9) {
        return {};
    }
    if (value == 0.0) {
        return {0, 1, true};
    }

    const bool neg = value < 0.0;
    const double v = std::fabs(value);
    const double scale_tol = tol * (v > 1.0 ? v : 1.0);

    std::int64_t p0 = 0;
    std::int64_t q0 = 1;
    std::int64_t p1 = 1;
    std::int64_t q1 = 0;

    double rem = v;
    for (int iter = 0; iter < 64; ++iter) {
        const double a_dbl = std::floor(rem);
        if (a_dbl > static_cast<double>(max_den)) {
            break;
        }
        const auto a = static_cast<std::int64_t>(a_dbl);
        const std::int64_t p2 = a * p1 + p0;
        const std::int64_t q2 = a * q1 + q0;
        if (q2 > max_den) {
            break;
        }

        p0 = p1;
        q0 = q1;
        p1 = p2;
        q1 = q2;

        const double approx = static_cast<double>(p1) / static_cast<double>(q1);
        if (std::fabs(v - approx) <= scale_tol) {
            return {neg ? -p1 : p1, q1, true};
        }

        const double frac = rem - a_dbl;
        if (frac < 1e-12) {
            break;
        }
        rem = 1.0 / frac;
    }

    if (q1 > 0 && q1 <= max_den) {
        const double approx = static_cast<double>(p1) / static_cast<double>(q1);
        if (std::fabs(v - approx) <= scale_tol) {
            return {neg ? -p1 : p1, q1, true};
        }
    }
    return {};
}

void format_number(double value, char* out, std::size_t out_size) noexcept {
    if (out == nullptr || out_size == 0) {
        return;
    }
    if (value == 0.0) {
        value = 0.0;
    }
    std::snprintf(out, out_size, "%.10g", value);
}

void format_result(double value, bool prefer_fraction, char* out, std::size_t out_size) noexcept {
    if (out == nullptr || out_size == 0) {
        return;
    }
    if (prefer_fraction) {
        const Fraction frac = to_fraction(value);
        if (frac.valid && frac.den > 1) {
            std::snprintf(out, out_size, "%lld/%lld",
                          static_cast<long long>(frac.num),
                          static_cast<long long>(frac.den));
            return;
        }
    }
    format_number(value, out, out_size);
}

} // namespace jnumcalc
