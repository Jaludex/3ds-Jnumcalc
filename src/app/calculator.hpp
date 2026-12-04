#pragma once

#include "core/eval.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace jnumcalc {

// ---- Layout constants ----

inline constexpr std::size_t kMaxInputLen = 160;
inline constexpr std::size_t kMaxHistory = 32;
inline constexpr std::size_t kKeypadCols = 5;
inline constexpr std::size_t kKeypadRows = 7;
inline constexpr std::size_t kKeypadCount = kKeypadCols * kKeypadRows;

// ---- Geometry & keypad types ----

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    [[nodiscard]] constexpr bool contains(int px, int py) const noexcept {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

inline constexpr Rect kFracToggleRect{128, 2, 72, 20};

enum class KeyStyle : std::uint8_t {
    number,
    op,
    func,
    action,
    accent,
    toggle,
};

enum class KeyAction : std::uint8_t {
    insert,
    evaluate,
    backspace,
    clear,
    cursor_left,
    cursor_right,
    toggle_shift,
    toggle_angle,
};

struct KeySpec {
    const char* label = "";
    const char* insert_text = "";
    KeyAction action = KeyAction::insert;
    KeyStyle style = KeyStyle::number;
    bool auto_unshift = false;
};

// ---- Calculator state ----

struct HistoryEntry {
    std::array<char, kMaxInputLen + 1> expr{};
    double result = 0.0;
    bool degrees = false;
};

struct Fraction {
    std::int64_t num = 0;
    std::int64_t den = 1;
    bool valid = false;
};

struct CalculatorState {
    std::array<char, kMaxInputLen + 1> input{};
    std::size_t input_len = 0;
    std::size_t cursor = 0;
    bool degrees = false;
    bool shift = false;
    bool prefer_fraction = true;
    double last_ans = 0.0;
    bool has_ans = false;
    bool just_evaluated = false;
    EvalError last_error = EvalError::none;
    std::size_t last_error_pos = 0;
    std::array<HistoryEntry, kMaxHistory> history{};
    std::size_t history_count = 0;
    std::size_t scroll_offset = 0;
};

// ---- Keypad API ----

[[nodiscard]] Rect key_rect(std::size_t index) noexcept;
[[nodiscard]] const KeySpec& key_spec(std::size_t index, bool shift, bool degrees) noexcept;
[[nodiscard]] int hit_test_key(int touch_x, int touch_y) noexcept;
void press_key(CalculatorState& state, std::size_t key_index) noexcept;

// ---- Editor & evaluation API ----

void insert_text(CalculatorState& state, std::string_view text) noexcept;
void backspace(CalculatorState& state) noexcept;
void clear_input(CalculatorState& state) noexcept;
void move_cursor_left(CalculatorState& state) noexcept;
void move_cursor_right(CalculatorState& state) noexcept;
void evaluate_current(CalculatorState& state) noexcept;

// ---- History & formatting helpers ----

void scroll_history_up(CalculatorState& state, std::size_t visible_rows) noexcept;
void scroll_history_down(CalculatorState& state) noexcept;
void toggle_fraction_mode(CalculatorState& state) noexcept;
[[nodiscard]] const char* error_message(EvalError err) noexcept;
[[nodiscard]] Fraction to_fraction(double value, std::int64_t max_den = 10000, double tol = 1e-9) noexcept;
void format_number(double value, char* out, std::size_t out_size) noexcept;
void format_result(double value, bool prefer_fraction, char* out, std::size_t out_size) noexcept;

} // namespace jnumcalc
