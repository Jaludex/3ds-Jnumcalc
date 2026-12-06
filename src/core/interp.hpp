#pragma once

#include "core/eval.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace jnumcalc {

// ---- Constants ----

inline constexpr std::size_t kMaxDataPoints = 16;
inline constexpr std::size_t kMaxPolyDegree = 4;

// ---- Types ----

enum class InterpMethod : std::uint8_t {
    lagrange,
    newton_dd,
    cubic_spline,
    least_squares,
};

enum class InterpStatus : std::uint8_t {
    ok,
    too_few_points,
    duplicate_x,
    singular_matrix,
    invalid_input,
};

struct DataPoint {
    double x = 0.0;
    double y = 0.0;
};

struct InterpModel {
    InterpStatus status = InterpStatus::too_few_points;
    InterpMethod method = InterpMethod::lagrange;
    std::size_t count = 0;
    std::size_t degree = 1;
    std::array<DataPoint, kMaxDataPoints> pts{};
    std::array<double, kMaxDataPoints> dd_coef{};
    std::array<double, kMaxDataPoints> sp_a{};
    std::array<double, kMaxDataPoints> sp_b{};
    std::array<double, kMaxDataPoints> sp_c{};
    std::array<double, kMaxDataPoints> sp_d{};
    std::array<double, kMaxPolyDegree + 1> ls_coef{};
    double r_squared = 0.0;
    double rmse = 0.0;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return status == InterpStatus::ok;
    }
};

// ---- Public API ----

[[nodiscard]] InterpModel fit_interpolation(
    const DataPoint* pts,
    std::size_t count,
    InterpMethod method,
    std::size_t ls_degree = 1
) noexcept;

[[nodiscard]] EvalResult eval_interpolation(const InterpModel& model, double x) noexcept;
[[nodiscard]] const char* interp_method_name(InterpMethod method) noexcept;
[[nodiscard]] const char* interp_status_message(InterpStatus status) noexcept;

} // namespace jnumcalc
