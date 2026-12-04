#include "core/eval.hpp"

#include <cmath>
#include <cstdlib>

namespace jnumcalc {

namespace {

// ---- Mathematical constants ----

constexpr double kPi = 3.14159265358979323846;
constexpr double kEulerE = 2.71828182845904523536;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kRadToDeg = 180.0 / kPi;

// ---- Character helpers ----

constexpr bool is_space(char ch) noexcept {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

constexpr bool is_digit(char ch) noexcept {
    return ch >= '0' && ch <= '9';
}

constexpr bool is_alpha(char ch) noexcept {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

constexpr bool is_alnum(char ch) noexcept {
    return is_alpha(ch) || is_digit(ch);
}

constexpr char to_lower(char ch) noexcept {
    return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
}

constexpr bool str_eq(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

// ---- Lexer types ----

enum class TokenKind : std::uint8_t {
    eof = 0,
    number,
    constant,
    var_x,
    var_ans,
    param,
    function,
    plus,
    minus,
    mul,
    div,
    pow,
    factorial,
    lparen,
    rparen,
    comma,
};

struct Token {
    TokenKind kind = TokenKind::eof;
    std::size_t pos = 0;
    double number = 0.0;
    std::uint8_t param_idx = 0;
    OpCode fn_op = OpCode::fn_sin;
    std::uint8_t fn_arity = 1;
};

struct FunctionEntry {
    std::string_view name;
    OpCode op;
    std::uint8_t arity;
};

constexpr std::array<FunctionEntry, 16> kBuiltinFunctions = {{
    {"sin", OpCode::fn_sin, 1},
    {"cos", OpCode::fn_cos, 1},
    {"tan", OpCode::fn_tan, 1},
    {"asin", OpCode::fn_asin, 1},
    {"acos", OpCode::fn_acos, 1},
    {"atan", OpCode::fn_atan, 1},
    {"ln", OpCode::fn_ln, 1},
    {"log", OpCode::fn_log10, 1},
    {"log10", OpCode::fn_log10, 1},
    {"logb", OpCode::fn_logb, 2},
    {"exp", OpCode::fn_exp, 1},
    {"sqrt", OpCode::fn_sqrt, 1},
    {"abs", OpCode::fn_abs, 1},
    {"floor", OpCode::fn_floor, 1},
    {"ceil", OpCode::fn_ceil, 1},
    {"pow", OpCode::fn_pow, 2},
}};

constexpr bool ends_value(TokenKind kind) noexcept {
    return kind == TokenKind::number || kind == TokenKind::constant ||
           kind == TokenKind::var_x || kind == TokenKind::var_ans ||
           kind == TokenKind::param || kind == TokenKind::rparen ||
           kind == TokenKind::factorial;
}

constexpr bool starts_value(TokenKind kind) noexcept {
    return kind == TokenKind::number || kind == TokenKind::constant ||
           kind == TokenKind::var_x || kind == TokenKind::var_ans ||
           kind == TokenKind::param || kind == TokenKind::function ||
           kind == TokenKind::lparen;
}

// ---- Tokenizer ----

struct Lexer {
    std::string_view input;
    std::size_t index = 0;

    EvalError next(Token& out) noexcept {
        while (index < input.size() && is_space(input[index])) {
            ++index;
        }
        if (index >= input.size()) {
            out = Token{TokenKind::eof, index};
            return EvalError::none;
        }

        const std::size_t start = index;
        const char ch = input[index];

        if (is_digit(ch) || ch == '.') {
            return read_number(start, out);
        }
        if (is_alpha(ch)) {
            return read_identifier(start, out);
        }

        ++index;
        out.pos = start;
        switch (ch) {
        case '+':
            out.kind = TokenKind::plus;
            return EvalError::none;
        case '-':
            out.kind = TokenKind::minus;
            return EvalError::none;
        case '*':
            out.kind = TokenKind::mul;
            return EvalError::none;
        case '/':
            out.kind = TokenKind::div;
            return EvalError::none;
        case '^':
            out.kind = TokenKind::pow;
            return EvalError::none;
        case '!':
            out.kind = TokenKind::factorial;
            return EvalError::none;
        case '(':
            out.kind = TokenKind::lparen;
            return EvalError::none;
        case ')':
            out.kind = TokenKind::rparen;
            return EvalError::none;
        case ',':
            out.kind = TokenKind::comma;
            return EvalError::none;
        default:
            return EvalError::syntax_error;
        }
    }

    EvalError read_number(std::size_t start, Token& out) noexcept {
        bool has_digits = false;
        while (index < input.size() && is_digit(input[index])) {
            has_digits = true;
            ++index;
        }
        if (index < input.size() && input[index] == '.') {
            ++index;
            while (index < input.size() && is_digit(input[index])) {
                has_digits = true;
                ++index;
            }
        }
        if (!has_digits) {
            return EvalError::syntax_error;
        }

        if (index < input.size() && (input[index] == 'e' || input[index] == 'E')) {
            ++index;
            if (index < input.size() && (input[index] == '+' || input[index] == '-')) {
                ++index;
            }
            bool has_exp_digits = false;
            while (index < input.size() && is_digit(input[index])) {
                has_exp_digits = true;
                ++index;
            }
            if (!has_exp_digits) {
                return EvalError::syntax_error;
            }
        }

        const std::size_t len = index - start;
        char buf[64];
        if (len >= sizeof(buf)) {
            return EvalError::syntax_error;
        }
        for (std::size_t i = 0; i < len; ++i) {
            buf[i] = input[start + i];
        }
        buf[len] = '\0';

        char* end_ptr = nullptr;
        const double value = std::strtod(buf, &end_ptr);
        if (end_ptr != buf + len) {
            return EvalError::syntax_error;
        }
        if (!std::isfinite(value)) {
            return EvalError::non_finite;
        }

        out = Token{TokenKind::number, start, value};
        return EvalError::none;
    }

    EvalError read_identifier(std::size_t start, Token& out) noexcept {
        char buf[32];
        std::size_t len = 0;
        while (index < input.size() && is_alnum(input[index])) {
            if (len + 1 >= sizeof(buf)) {
                return EvalError::unknown_identifier;
            }
            buf[len++] = to_lower(input[index]);
            ++index;
        }
        buf[len] = '\0';
        const std::string_view name{buf, len};

        out = Token{};
        out.pos = start;

        if (str_eq(name, "pi")) {
            out.kind = TokenKind::constant;
            out.number = kPi;
            return EvalError::none;
        }
        if (str_eq(name, "e")) {
            out.kind = TokenKind::constant;
            out.number = kEulerE;
            return EvalError::none;
        }
        if (str_eq(name, "x")) {
            out.kind = TokenKind::var_x;
            return EvalError::none;
        }
        if (str_eq(name, "ans")) {
            out.kind = TokenKind::var_ans;
            return EvalError::none;
        }

        for (const auto& fn : kBuiltinFunctions) {
            if (str_eq(name, fn.name)) {
                out.kind = TokenKind::function;
                out.fn_op = fn.op;
                out.fn_arity = fn.arity;
                return EvalError::none;
            }
        }

        if (len == 1 && buf[0] >= 'a' && buf[0] <= 'z') {
            out.kind = TokenKind::param;
            out.param_idx = static_cast<std::uint8_t>(buf[0] - 'a');
            return EvalError::none;
        }

        return EvalError::unknown_identifier;
    }
};

// ---- Shunting-yard parser ----

enum class OpEntryKind : std::uint8_t {
    add,
    sub,
    mul,
    div,
    pow,
    unary_neg,
    unary_pos,
    lparen,
    func_lparen,
};

struct OpEntry {
    OpEntryKind kind = OpEntryKind::lparen;
    OpCode fn_op = OpCode::fn_sin;
    std::uint8_t expected_arity = 0;
    std::uint8_t arg_count = 0;
    std::size_t pos = 0;
};

constexpr bool is_operator(OpEntryKind kind) noexcept {
    return kind == OpEntryKind::add || kind == OpEntryKind::sub ||
           kind == OpEntryKind::mul || kind == OpEntryKind::div ||
           kind == OpEntryKind::pow || kind == OpEntryKind::unary_neg ||
           kind == OpEntryKind::unary_pos;
}

constexpr int precedence(OpEntryKind kind) noexcept {
    switch (kind) {
    case OpEntryKind::add:
    case OpEntryKind::sub:
        return 1;
    case OpEntryKind::mul:
    case OpEntryKind::div:
        return 2;
    case OpEntryKind::unary_neg:
    case OpEntryKind::unary_pos:
        return 3;
    case OpEntryKind::pow:
        return 4;
    default:
        return 0;
    }
}

constexpr bool is_left_associative(OpEntryKind kind) noexcept {
    return kind == OpEntryKind::add || kind == OpEntryKind::sub ||
           kind == OpEntryKind::mul || kind == OpEntryKind::div;
}

bool emit_instruction(CompiledExpr& expr, const Instruction& inst) noexcept {
    if (expr.length >= kMaxInstructions) {
        return false;
    }
    expr.code[expr.length++] = inst;
    return true;
}

bool emit_operator(CompiledExpr& expr, OpEntryKind kind) noexcept {
    switch (kind) {
    case OpEntryKind::add:
        return emit_instruction(expr, Instruction{OpCode::add});
    case OpEntryKind::sub:
        return emit_instruction(expr, Instruction{OpCode::sub});
    case OpEntryKind::mul:
        return emit_instruction(expr, Instruction{OpCode::mul});
    case OpEntryKind::div:
        return emit_instruction(expr, Instruction{OpCode::div});
    case OpEntryKind::pow:
        return emit_instruction(expr, Instruction{OpCode::pow});
    case OpEntryKind::unary_neg:
        return emit_instruction(expr, Instruction{OpCode::neg});
    case OpEntryKind::unary_pos:
        return true;
    default:
        return false;
    }
}

OpEntryKind to_binary_op(TokenKind kind) noexcept {
    switch (kind) {
    case TokenKind::plus:
        return OpEntryKind::add;
    case TokenKind::minus:
        return OpEntryKind::sub;
    case TokenKind::mul:
        return OpEntryKind::mul;
    case TokenKind::div:
        return OpEntryKind::div;
    case TokenKind::pow:
        return OpEntryKind::pow;
    default:
        return OpEntryKind::add;
    }
}

// ---- Math helpers ----

EvalResult apply_unary(OpCode op, double a, bool degrees) noexcept {
    double res = 0.0;
    switch (op) {
    case OpCode::neg:
        res = -a;
        break;
    case OpCode::factorial: {
        if (!std::isfinite(a) || a < 0.0 || std::floor(a) != a) {
            return {0.0, EvalError::domain_error};
        }
        if (a > 170.0) {
            return {0.0, EvalError::non_finite};
        }
        const int n = static_cast<int>(a);
        res = 1.0;
        for (int i = 2; i <= n; ++i) {
            res *= static_cast<double>(i);
        }
        break;
    }
    case OpCode::fn_sin:
        res = std::sin(degrees ? a * kDegToRad : a);
        break;
    case OpCode::fn_cos:
        res = std::cos(degrees ? a * kDegToRad : a);
        break;
    case OpCode::fn_tan:
        res = std::tan(degrees ? a * kDegToRad : a);
        break;
    case OpCode::fn_asin:
        if (a < -1.0 || a > 1.0) {
            return {0.0, EvalError::domain_error};
        }
        res = std::asin(a);
        if (degrees) {
            res *= kRadToDeg;
        }
        break;
    case OpCode::fn_acos:
        if (a < -1.0 || a > 1.0) {
            return {0.0, EvalError::domain_error};
        }
        res = std::acos(a);
        if (degrees) {
            res *= kRadToDeg;
        }
        break;
    case OpCode::fn_atan:
        res = std::atan(a);
        if (degrees) {
            res *= kRadToDeg;
        }
        break;
    case OpCode::fn_ln:
        if (a <= 0.0) {
            return {0.0, EvalError::domain_error};
        }
        res = std::log(a);
        break;
    case OpCode::fn_log10:
        if (a <= 0.0) {
            return {0.0, EvalError::domain_error};
        }
        res = std::log10(a);
        break;
    case OpCode::fn_exp:
        res = std::exp(a);
        break;
    case OpCode::fn_sqrt:
        if (a < 0.0) {
            return {0.0, EvalError::domain_error};
        }
        res = std::sqrt(a);
        break;
    case OpCode::fn_abs:
        res = std::fabs(a);
        break;
    case OpCode::fn_floor:
        res = std::floor(a);
        break;
    case OpCode::fn_ceil:
        res = std::ceil(a);
        break;
    default:
        return {0.0, EvalError::syntax_error};
    }

    if (!std::isfinite(res)) {
        return {0.0, EvalError::non_finite};
    }
    return {res, EvalError::none};
}

EvalResult apply_binary(OpCode op, double a, double b) noexcept {
    double res = 0.0;
    switch (op) {
    case OpCode::add:
        res = a + b;
        break;
    case OpCode::sub:
        res = a - b;
        break;
    case OpCode::mul:
        res = a * b;
        break;
    case OpCode::div:
        if (b == 0.0) {
            return {0.0, EvalError::division_by_zero};
        }
        res = a / b;
        break;
    case OpCode::pow:
    case OpCode::fn_pow:
        if (a == 0.0 && b < 0.0) {
            return {0.0, EvalError::division_by_zero};
        }
        if (a < 0.0 && std::floor(b) != b) {
            return {0.0, EvalError::domain_error};
        }
        res = std::pow(a, b);
        break;
    case OpCode::fn_logb:
        if (a <= 0.0 || a == 1.0 || b <= 0.0) {
            return {0.0, EvalError::domain_error};
        }
        res = std::log(b) / std::log(a);
        break;
    default:
        return {0.0, EvalError::syntax_error};
    }

    if (!std::isfinite(res)) {
        return {0.0, EvalError::non_finite};
    }
    return {res, EvalError::none};
}

} // namespace

// ---- Compiler ----

CompileResult compile_expr(std::string_view input) noexcept {
    CompileResult out{};
    Lexer lexer{input, 0};

    std::array<OpEntry, kMaxInstructions> op_stack{};
    std::size_t op_sp = 0;

    bool has_tokens = false;
    bool expect_operand = true;
    TokenKind prev_kind = TokenKind::eof;

    auto push_op = [&](const OpEntry& entry) noexcept -> bool {
        if (op_sp >= op_stack.size()) {
            return false;
        }
        op_stack[op_sp++] = entry;
        return true;
    };

    auto process_binary_mul = [&](std::size_t pos) noexcept -> EvalError {
        const OpEntryKind op_kind = OpEntryKind::mul;
        const int prec = precedence(op_kind);
        while (op_sp > 0 && is_operator(op_stack[op_sp - 1].kind)) {
            const OpEntryKind top_kind = op_stack[op_sp - 1].kind;
            if (precedence(top_kind) >= prec) {
                if (!emit_operator(out.expr, top_kind)) {
                    return EvalError::expression_too_long;
                }
                --op_sp;
            } else {
                break;
            }
        }
        if (!push_op(OpEntry{op_kind, OpCode::fn_sin, 0, 0, pos})) {
            return EvalError::stack_overflow;
        }
        expect_operand = true;
        return EvalError::none;
    };

    while (true) {
        Token tok{};
        const EvalError lex_err = lexer.next(tok);
        if (lex_err != EvalError::none) {
            out.error = lex_err;
            out.error_pos = lexer.index;
            return out;
        }
        if (tok.kind == TokenKind::eof) {
            break;
        }

        has_tokens = true;

        if (!expect_operand && ends_value(prev_kind) && starts_value(tok.kind)) {
            const EvalError mul_err = process_binary_mul(tok.pos);
            if (mul_err != EvalError::none) {
                out.error = mul_err;
                out.error_pos = tok.pos;
                return out;
            }
        }

        switch (tok.kind) {
        case TokenKind::number:
        case TokenKind::constant:
            if (!expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            if (!emit_instruction(out.expr, Instruction{OpCode::push_const, 0, tok.number})) {
                out.error = EvalError::expression_too_long;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = false;
            break;

        case TokenKind::var_x:
            if (!expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            if (!emit_instruction(out.expr, Instruction{OpCode::push_x})) {
                out.error = EvalError::expression_too_long;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = false;
            break;

        case TokenKind::var_ans:
            if (!expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            if (!emit_instruction(out.expr, Instruction{OpCode::push_ans})) {
                out.error = EvalError::expression_too_long;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = false;
            break;

        case TokenKind::param:
            if (!expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            if (!emit_instruction(out.expr, Instruction{OpCode::push_param, tok.param_idx})) {
                out.error = EvalError::expression_too_long;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = false;
            break;

        case TokenKind::function: {
            if (!expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            Token next_tok{};
            const EvalError next_err = lexer.next(next_tok);
            if (next_err != EvalError::none) {
                out.error = next_err;
                out.error_pos = lexer.index;
                return out;
            }
            if (next_tok.kind != TokenKind::lparen) {
                out.error = EvalError::syntax_error;
                out.error_pos = next_tok.pos;
                return out;
            }
            if (!push_op(OpEntry{OpEntryKind::func_lparen, tok.fn_op, tok.fn_arity, 0, tok.pos})) {
                out.error = EvalError::stack_overflow;
                out.error_pos = tok.pos;
                return out;
            }
            tok.kind = TokenKind::lparen;
            expect_operand = true;
            break;
        }

        case TokenKind::lparen:
            if (!expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            if (!push_op(OpEntry{OpEntryKind::lparen, OpCode::fn_sin, 0, 0, tok.pos})) {
                out.error = EvalError::stack_overflow;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = true;
            break;

        case TokenKind::rparen: {
            if (expect_operand) {
                if (op_sp > 0 && op_stack[op_sp - 1].kind == OpEntryKind::func_lparen &&
                    op_stack[op_sp - 1].arg_count == 0) {
                    out.error = EvalError::wrong_arg_count;
                } else {
                    out.error = EvalError::syntax_error;
                }
                out.error_pos = tok.pos;
                return out;
            }

            while (op_sp > 0 && is_operator(op_stack[op_sp - 1].kind)) {
                if (!emit_operator(out.expr, op_stack[op_sp - 1].kind)) {
                    out.error = EvalError::expression_too_long;
                    out.error_pos = tok.pos;
                    return out;
                }
                --op_sp;
            }

            if (op_sp == 0) {
                out.error = EvalError::mismatched_parens;
                out.error_pos = tok.pos;
                return out;
            }

            const OpEntry top = op_stack[--op_sp];
            if (top.kind == OpEntryKind::func_lparen) {
                const std::uint8_t total_args = static_cast<std::uint8_t>(top.arg_count + 1);
                if (total_args != top.expected_arity) {
                    out.error = EvalError::wrong_arg_count;
                    out.error_pos = top.pos;
                    return out;
                }
                if (!emit_instruction(out.expr, Instruction{top.fn_op})) {
                    out.error = EvalError::expression_too_long;
                    out.error_pos = tok.pos;
                    return out;
                }
            }
            expect_operand = false;
            break;
        }

        case TokenKind::comma: {
            if (expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }

            while (op_sp > 0 && is_operator(op_stack[op_sp - 1].kind)) {
                if (!emit_operator(out.expr, op_stack[op_sp - 1].kind)) {
                    out.error = EvalError::expression_too_long;
                    out.error_pos = tok.pos;
                    return out;
                }
                --op_sp;
            }

            if (op_sp == 0 || op_stack[op_sp - 1].kind != OpEntryKind::func_lparen) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            ++op_stack[op_sp - 1].arg_count;
            expect_operand = true;
            break;
        }

        case TokenKind::factorial:
            if (expect_operand) {
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }
            if (!emit_instruction(out.expr, Instruction{OpCode::factorial})) {
                out.error = EvalError::expression_too_long;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = false;
            break;

        case TokenKind::plus:
        case TokenKind::minus:
        case TokenKind::mul:
        case TokenKind::div:
        case TokenKind::pow: {
            if (expect_operand) {
                if (tok.kind == TokenKind::plus) {
                    if (!push_op(OpEntry{OpEntryKind::unary_pos, OpCode::fn_sin, 0, 0, tok.pos})) {
                        out.error = EvalError::stack_overflow;
                        out.error_pos = tok.pos;
                        return out;
                    }
                    break;
                }
                if (tok.kind == TokenKind::minus) {
                    if (!push_op(OpEntry{OpEntryKind::unary_neg, OpCode::fn_sin, 0, 0, tok.pos})) {
                        out.error = EvalError::stack_overflow;
                        out.error_pos = tok.pos;
                        return out;
                    }
                    break;
                }
                out.error = EvalError::syntax_error;
                out.error_pos = tok.pos;
                return out;
            }

            const OpEntryKind op_kind = to_binary_op(tok.kind);
            const int prec = precedence(op_kind);
            const bool left_assoc = is_left_associative(op_kind);

            while (op_sp > 0 && is_operator(op_stack[op_sp - 1].kind)) {
                const OpEntryKind top_kind = op_stack[op_sp - 1].kind;
                const int top_prec = precedence(top_kind);
                if ((left_assoc && top_prec >= prec) || (!left_assoc && top_prec > prec)) {
                    if (!emit_operator(out.expr, top_kind)) {
                        out.error = EvalError::expression_too_long;
                        out.error_pos = tok.pos;
                        return out;
                    }
                    --op_sp;
                } else {
                    break;
                }
            }

            if (!push_op(OpEntry{op_kind, OpCode::fn_sin, 0, 0, tok.pos})) {
                out.error = EvalError::stack_overflow;
                out.error_pos = tok.pos;
                return out;
            }
            expect_operand = true;
            break;
        }

        case TokenKind::eof:
            break;
        }

        prev_kind = tok.kind;
    }

    if (!has_tokens) {
        out.error = EvalError::empty_expression;
        out.error_pos = 0;
        return out;
    }

    if (expect_operand) {
        out.error = EvalError::syntax_error;
        out.error_pos = input.size();
        return out;
    }

    while (op_sp > 0) {
        const OpEntry top = op_stack[--op_sp];
        if (top.kind == OpEntryKind::lparen || top.kind == OpEntryKind::func_lparen) {
            out.error = EvalError::mismatched_parens;
            out.error_pos = top.pos;
            return out;
        }
        if (!emit_operator(out.expr, top.kind)) {
            out.error = EvalError::expression_too_long;
            out.error_pos = top.pos;
            return out;
        }
    }

    return out;
}

// ---- Evaluator ----

EvalResult evaluate(const CompiledExpr& expr, const EvalContext& ctx) noexcept {
    if (expr.empty()) {
        return {0.0, EvalError::empty_expression};
    }

    std::array<double, kEvalStackSize> stack{};
    std::size_t sp = 0;

    for (std::size_t i = 0; i < expr.length; ++i) {
        const Instruction& inst = expr.code[i];
        switch (inst.op) {
        case OpCode::push_const:
            if (sp >= kEvalStackSize) {
                return {0.0, EvalError::stack_overflow};
            }
            stack[sp++] = inst.value;
            break;

        case OpCode::push_x:
            if (sp >= kEvalStackSize) {
                return {0.0, EvalError::stack_overflow};
            }
            if (!std::isfinite(ctx.x)) {
                return {0.0, EvalError::non_finite};
            }
            stack[sp++] = ctx.x;
            break;

        case OpCode::push_ans:
            if (sp >= kEvalStackSize) {
                return {0.0, EvalError::stack_overflow};
            }
            if (!std::isfinite(ctx.ans)) {
                return {0.0, EvalError::non_finite};
            }
            stack[sp++] = ctx.ans;
            break;

        case OpCode::push_param: {
            if (sp >= kEvalStackSize) {
                return {0.0, EvalError::stack_overflow};
            }
            if (inst.arg >= 26 || (ctx.param_mask & (std::uint32_t{1} << inst.arg)) == 0U) {
                return {0.0, EvalError::unknown_variable};
            }
            const double val = ctx.params[inst.arg];
            if (!std::isfinite(val)) {
                return {0.0, EvalError::non_finite};
            }
            stack[sp++] = val;
            break;
        }

        case OpCode::add:
        case OpCode::sub:
        case OpCode::mul:
        case OpCode::div:
        case OpCode::pow:
        case OpCode::fn_pow:
        case OpCode::fn_logb: {
            if (sp < 2) {
                return {0.0, EvalError::syntax_error};
            }
            const double b = stack[--sp];
            const double a = stack[--sp];
            const EvalResult res = apply_binary(inst.op, a, b);
            if (!res.ok()) {
                return res;
            }
            stack[sp++] = res.value;
            break;
        }

        case OpCode::neg:
        case OpCode::factorial:
        case OpCode::fn_sin:
        case OpCode::fn_cos:
        case OpCode::fn_tan:
        case OpCode::fn_asin:
        case OpCode::fn_acos:
        case OpCode::fn_atan:
        case OpCode::fn_ln:
        case OpCode::fn_log10:
        case OpCode::fn_exp:
        case OpCode::fn_sqrt:
        case OpCode::fn_abs:
        case OpCode::fn_floor:
        case OpCode::fn_ceil: {
            if (sp < 1) {
                return {0.0, EvalError::syntax_error};
            }
            const double a = stack[--sp];
            const EvalResult res = apply_unary(inst.op, a, ctx.degrees);
            if (!res.ok()) {
                return res;
            }
            stack[sp++] = res.value;
            break;
        }
        }
    }

    if (sp != 1) {
        return {0.0, EvalError::syntax_error};
    }
    if (!std::isfinite(stack[0])) {
        return {0.0, EvalError::non_finite};
    }
    return {stack[0], EvalError::none};
}

EvalResult evaluate_expression(std::string_view input, const EvalContext& ctx) noexcept {
    const CompileResult compiled = compile_expr(input);
    if (!compiled.ok()) {
        return {0.0, compiled.error};
    }
    return evaluate(compiled.expr, ctx);
}

} // namespace jnumcalc
