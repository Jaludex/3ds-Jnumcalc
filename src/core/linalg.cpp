#include "core/linalg.hpp"

#include <cmath>

namespace jnumcalc {

namespace {

constexpr double kPivotEps = 1e-14;
constexpr double kDivergeLimit = 1e12;

double compute_residual_inf(const LinearSystem& sys, const std::array<double, kMaxMatrixSize>& x) noexcept {
    double max_res = 0.0;
    for (std::size_t i = 0; i < sys.n; ++i) {
        double sum = 0.0;
        for (std::size_t j = 0; j < sys.n; ++j) {
            sum += sys.a[i][j] * x[j];
        }
        const double err = std::fabs(sum - sys.b[i]);
        if (err > max_res) {
            max_res = err;
        }
    }
    return max_res;
}

LinearResult solve_gaussian(const LinearSystem& sys) noexcept {
    LinearResult res{};
    res.n = sys.n;
    const std::size_t n = sys.n;

    std::array<std::array<double, kMaxMatrixSize + 1>, kMaxMatrixSize> aug{};
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            aug[i][j] = sys.a[i][j];
        }
        aug[i][n] = sys.b[i];
    }

    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivot = col;
        double max_val = std::fabs(aug[col][col]);
        for (std::size_t r = col + 1; r < n; ++r) {
            const double cand = std::fabs(aug[r][col]);
            if (cand > max_val) {
                max_val = cand;
                pivot = r;
            }
        }
        if (max_val < kPivotEps) {
            res.status = LinearStatus::singular_matrix;
            return res;
        }
        if (pivot != col) {
            for (std::size_t c = col; c <= n; ++c) {
                const double tmp = aug[col][c];
                aug[col][c] = aug[pivot][c];
                aug[pivot][c] = tmp;
            }
        }
        for (std::size_t r = col + 1; r < n; ++r) {
            const double factor = aug[r][col] / aug[col][col];
            for (std::size_t c = col; c <= n; ++c) {
                aug[r][c] -= factor * aug[col][c];
            }
        }
    }

    for (std::size_t i = n; i > 0; --i) {
        const std::size_t row = i - 1;
        double sum = aug[row][n];
        for (std::size_t c = row + 1; c < n; ++c) {
            sum -= aug[row][c] * res.x[c];
        }
        res.x[row] = sum / aug[row][row];
    }

    res.residual_norm = compute_residual_inf(sys, res.x);
    res.status = LinearStatus::ok;
    return res;
}

LinearResult solve_lu(const LinearSystem& sys) noexcept {
    LinearResult res{};
    res.n = sys.n;
    const std::size_t n = sys.n;

    std::array<std::array<double, kMaxMatrixSize>, kMaxMatrixSize> lu{};
    std::array<std::size_t, kMaxMatrixSize> perm{};
    for (std::size_t i = 0; i < n; ++i) {
        perm[i] = i;
        for (std::size_t j = 0; j < n; ++j) {
            lu[i][j] = sys.a[i][j];
        }
    }

    for (std::size_t k = 0; k < n; ++k) {
        std::size_t pivot = k;
        double max_val = std::fabs(lu[k][k]);
        for (std::size_t r = k + 1; r < n; ++r) {
            const double cand = std::fabs(lu[r][k]);
            if (cand > max_val) {
                max_val = cand;
                pivot = r;
            }
        }
        if (max_val < kPivotEps) {
            res.status = LinearStatus::singular_matrix;
            return res;
        }
        if (pivot != k) {
            const std::size_t p_tmp = perm[k];
            perm[k] = perm[pivot];
            perm[pivot] = p_tmp;
            for (std::size_t c = 0; c < n; ++c) {
                const double tmp = lu[k][c];
                lu[k][c] = lu[pivot][c];
                lu[pivot][c] = tmp;
            }
        }
        for (std::size_t r = k + 1; r < n; ++r) {
            lu[r][k] /= lu[k][k];
            for (std::size_t c = k + 1; c < n; ++c) {
                lu[r][c] -= lu[r][k] * lu[k][c];
            }
        }
    }

    // Forward substitution: L y = P b
    std::array<double, kMaxMatrixSize> y{};
    for (std::size_t i = 0; i < n; ++i) {
        double sum = sys.b[perm[i]];
        for (std::size_t j = 0; j < i; ++j) {
            sum -= lu[i][j] * y[j];
        }
        y[i] = sum;
    }

    // Back substitution: U x = y
    for (std::size_t i = n; i > 0; --i) {
        const std::size_t row = i - 1;
        double sum = y[row];
        for (std::size_t c = row + 1; c < n; ++c) {
            sum -= lu[row][c] * res.x[c];
        }
        res.x[row] = sum / lu[row][row];
    }

    res.residual_norm = compute_residual_inf(sys, res.x);
    res.status = LinearStatus::ok;
    return res;
}

LinearResult solve_iterative(const LinearSystem& sys, const LinearConfig& cfg, bool gauss_seidel) noexcept {
    LinearResult res{};
    res.n = sys.n;
    const std::size_t n = sys.n;

    for (std::size_t i = 0; i < n; ++i) {
        if (std::fabs(sys.a[i][i]) < kPivotEps) {
            res.status = LinearStatus::zero_diagonal;
            return res;
        }
    }

    const std::size_t max_iter = (cfg.max_iter < 1) ? 1 : ((cfg.max_iter > 512) ? 512 : cfg.max_iter);
    const double tol = (std::isfinite(cfg.tol) && cfg.tol > 0.0) ? cfg.tol : 1e-6;

    for (std::size_t iter = 1; iter <= max_iter; ++iter) {
        std::array<double, kMaxMatrixSize> x_prev = res.x;
        double max_diff = 0.0;

        for (std::size_t i = 0; i < n; ++i) {
            double sum = sys.b[i];
            for (std::size_t j = 0; j < n; ++j) {
                if (j != i) {
                    const double xj = gauss_seidel ? res.x[j] : x_prev[j];
                    sum -= sys.a[i][j] * xj;
                }
            }
            const double xi_new = sum / sys.a[i][i];
            if (!std::isfinite(xi_new) || std::fabs(xi_new) > kDivergeLimit) {
                res.status = LinearStatus::diverged;
                res.iterations = iter;
                return res;
            }
            const double diff = std::fabs(xi_new - x_prev[i]);
            if (diff > max_diff) {
                max_diff = diff;
            }
            res.x[i] = xi_new;
        }

        res.iterations = iter;
        res.residual_norm = compute_residual_inf(sys, res.x);
        if (max_diff <= tol) {
            res.status = LinearStatus::ok;
            return res;
        }
    }

    res.status = LinearStatus::max_iterations;
    return res;
}

} // namespace

// ---- Public API ----

LinearResult solve_linear(const LinearSystem& sys, const LinearConfig& cfg) noexcept {
    LinearResult res{};
    if (sys.n < 2 || sys.n > kMaxMatrixSize) {
        res.status = LinearStatus::invalid_size;
        return res;
    }

    for (std::size_t i = 0; i < sys.n; ++i) {
        if (!std::isfinite(sys.b[i])) {
            res.status = LinearStatus::invalid_size;
            return res;
        }
        for (std::size_t j = 0; j < sys.n; ++j) {
            if (!std::isfinite(sys.a[i][j])) {
                res.status = LinearStatus::invalid_size;
                return res;
            }
        }
    }

    switch (cfg.method) {
    case LinearMethod::gaussian:
        return solve_gaussian(sys);
    case LinearMethod::lu:
        return solve_lu(sys);
    case LinearMethod::jacobi:
        return solve_iterative(sys, cfg, false);
    case LinearMethod::gauss_seidel:
        return solve_iterative(sys, cfg, true);
    }
    return res;
}

const char* linear_method_name(LinearMethod method) noexcept {
    switch (method) {
    case LinearMethod::gaussian:
        return "Gaussian";
    case LinearMethod::lu:
        return "LU (PA=LU)";
    case LinearMethod::jacobi:
        return "Jacobi";
    case LinearMethod::gauss_seidel:
        return "Gauss-Seidel";
    }
    return "Unknown";
}

const char* linear_status_message(LinearStatus status) noexcept {
    switch (status) {
    case LinearStatus::ok:
        return "Solved";
    case LinearStatus::invalid_size:
        return "Invalid matrix size/entry";
    case LinearStatus::singular_matrix:
        return "Singular matrix";
    case LinearStatus::zero_diagonal:
        return "Zero on diagonal";
    case LinearStatus::max_iterations:
        return "Max iterations reached";
    case LinearStatus::diverged:
        return "Method diverged";
    }
    return "Unknown";
}

} // namespace jnumcalc
