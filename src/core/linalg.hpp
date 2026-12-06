#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace jnumcalc {

// ---- Constants ----

inline constexpr std::size_t kMaxMatrixSize = 5;

// ---- Types ----

enum class LinearMethod : std::uint8_t {
    gaussian,
    lu,
    jacobi,
    gauss_seidel,
};

enum class LinearStatus : std::uint8_t {
    ok,
    invalid_size,
    singular_matrix,
    zero_diagonal,
    max_iterations,
    diverged,
};

struct LinearSystem {
    std::size_t n = 3;
    std::array<std::array<double, kMaxMatrixSize>, kMaxMatrixSize> a{};
    std::array<double, kMaxMatrixSize> b{};
};

struct LinearConfig {
    LinearMethod method = LinearMethod::gaussian;
    double tol = 1e-6;
    std::size_t max_iter = 64;
};

struct LinearResult {
    LinearStatus status = LinearStatus::invalid_size;
    std::size_t n = 0;
    std::array<double, kMaxMatrixSize> x{};
    double residual_norm = 0.0;
    std::size_t iterations = 0;

    [[nodiscard]] constexpr bool ok() const noexcept {
        return status == LinearStatus::ok;
    }
};

// ---- Public API ----

[[nodiscard]] LinearResult solve_linear(const LinearSystem& sys, const LinearConfig& cfg) noexcept;
[[nodiscard]] const char* linear_method_name(LinearMethod method) noexcept;
[[nodiscard]] const char* linear_status_message(LinearStatus status) noexcept;

} // namespace jnumcalc
