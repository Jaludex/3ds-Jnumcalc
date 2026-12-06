#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace jnumcalc {

// ---- Constants ----

inline constexpr std::size_t kMaxInstructions = 256;
inline constexpr std::size_t kEvalStackSize = 64;

// ---- Error & result types ----

enum class EvalError {
    none = 0,
    empty_expression,
    syntax_error,
    mismatched_parens,
    unknown_identifier,
    unknown_variable,
    wrong_arg_count,
    division_by_zero,
    domain_error,
    non_finite,
    expression_too_long,
    stack_overflow,
};

struct EvalResult {
    double value = 0.0;
    EvalError error = EvalError::none;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return error == EvalError::none;
    }
};

// ---- Evaluation context ----

struct EvalContext {
    double x = 0.0;
    double ans = 0.0;
    bool degrees = false;
    std::array<double, 26> params{};
    std::uint32_t param_mask = 0;

    void set_param(char name, double value) noexcept {
        const char lower = (name >= 'A' && name <= 'Z')
            ? static_cast<char>(name - 'A' + 'a')
            : name;
        if (lower < 'a' || lower > 'z') {
            return;
        }
        const auto idx = static_cast<std::size_t>(lower - 'a');
        params[idx] = value;
        param_mask |= (std::uint32_t{1} << idx);
    }

    [[nodiscard]] bool has_param(char name) const noexcept {
        const char lower = (name >= 'A' && name <= 'Z')
            ? static_cast<char>(name - 'A' + 'a')
            : name;
        if (lower < 'a' || lower > 'z') {
            return false;
        }
        const auto idx = static_cast<std::size_t>(lower - 'a');
        return (param_mask & (std::uint32_t{1} << idx)) != 0U;
    }
};

// ---- Bytecode representation ----

enum class OpCode : std::uint8_t {
    push_const,
    push_x,
    push_ans,
    push_param,
    add,
    sub,
    mul,
    div,
    pow,
    neg,
    factorial,
    fn_sin,
    fn_cos,
    fn_tan,
    fn_asin,
    fn_acos,
    fn_atan,
    fn_ln,
    fn_log10,
    fn_logb,
    fn_exp,
    fn_sqrt,
    fn_abs,
    fn_floor,
    fn_ceil,
    fn_pow,
};

struct Instruction {
    OpCode op = OpCode::push_const;
    std::uint8_t arg = 0;
    double value = 0.0;
};

struct CompiledExpr {
    std::array<Instruction, kMaxInstructions> code{};
    std::size_t length = 0;

    [[nodiscard]] constexpr bool empty() const noexcept {
        return length == 0;
    }
};

struct CompileResult {
    CompiledExpr expr{};
    EvalError error = EvalError::none;
    std::size_t error_pos = 0;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return error == EvalError::none;
    }
};

// ---- Public API ----

[[nodiscard]] CompileResult compile_expr(std::string_view input) noexcept;
[[nodiscard]] EvalResult evaluate(const CompiledExpr& expr, const EvalContext& ctx = {}) noexcept;
[[nodiscard]] EvalResult evaluate_expression(std::string_view input, const EvalContext& ctx = {}) noexcept;

} // namespace jnumcalc
