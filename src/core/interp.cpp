#include "core/interp.hpp"

#include <cmath>

namespace jnumcalc {

namespace {

constexpr double kDuplicateEps = 1e-12;
constexpr double kPivotEps = 1e-14;

bool has_duplicate_x(const DataPoint* pts, std::size_t count) noexcept {
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = i + 1; j < count; ++j) {
            if (std::fabs(pts[i].x - pts[j].x) <= kDuplicateEps) {
                return true;
            }
        }
    }
    return false;
}

void sort_points_by_x(std::array<DataPoint, kMaxDataPoints>& pts, std::size_t count) noexcept {
    for (std::size_t i = 1; i < count; ++i) {
        const DataPoint key = pts[i];
        std::size_t j = i;
        while (j > 0 && pts[j - 1].x > key.x) {
            pts[j] = pts[j - 1];
            --j;
        }
        pts[j] = key;
    }
}

void fit_newton_dd(InterpModel& model) noexcept {
    const std::size_t n = model.count;
    for (std::size_t i = 0; i < n; ++i) {
        model.dd_coef[i] = model.pts[i].y;
    }
    for (std::size_t j = 1; j < n; ++j) {
        for (std::size_t i = n - 1; i >= j; --i) {
            const double denom = model.pts[i].x - model.pts[i - j].x;
            model.dd_coef[i] = (model.dd_coef[i] - model.dd_coef[i - 1]) / denom;
            if (i == j) {
                break;
            }
        }
    }
    model.status = InterpStatus::ok;
}

void fit_cubic_spline(InterpModel& model) noexcept {
    const std::size_t n = model.count;
    sort_points_by_x(model.pts, n);

    std::array<double, kMaxDataPoints> h{};
    for (std::size_t i = 0; i + 1 < n; ++i) {
        h[i] = model.pts[i + 1].x - model.pts[i].x;
        if (h[i] <= kDuplicateEps) {
            model.status = InterpStatus::duplicate_x;
            return;
        }
    }

    // Natural cubic spline tridiagonal system for c[0..n-1] with c[0] = c[n-1] = 0.
    std::array<double, kMaxDataPoints> l{};
    std::array<double, kMaxDataPoints> mu{};
    std::array<double, kMaxDataPoints> z{};

    l[0] = 1.0;
    mu[0] = 0.0;
    z[0] = 0.0;

    for (std::size_t i = 1; i + 1 < n; ++i) {
        const double alpha = (3.0 / h[i]) * (model.pts[i + 1].y - model.pts[i].y) -
                             (3.0 / h[i - 1]) * (model.pts[i].y - model.pts[i - 1].y);
        l[i] = 2.0 * (model.pts[i + 1].x - model.pts[i - 1].x) - h[i - 1] * mu[i - 1];
        if (std::fabs(l[i]) <= kPivotEps) {
            model.status = InterpStatus::singular_matrix;
            return;
        }
        mu[i] = h[i] / l[i];
        z[i] = (alpha - h[i - 1] * z[i - 1]) / l[i];
    }

    l[n - 1] = 1.0;
    z[n - 1] = 0.0;
    model.sp_c[n - 1] = 0.0;

    for (std::size_t i = n - 1; i > 0; --i) {
        const std::size_t idx = i - 1;
        model.sp_c[idx] = z[idx] - mu[idx] * model.sp_c[idx + 1];
        model.sp_b[idx] = (model.pts[idx + 1].y - model.pts[idx].y) / h[idx] -
                          h[idx] * (model.sp_c[idx + 1] + 2.0 * model.sp_c[idx]) / 3.0;
        model.sp_d[idx] = (model.sp_c[idx + 1] - model.sp_c[idx]) / (3.0 * h[idx]);
        model.sp_a[idx] = model.pts[idx].y;
    }
    model.sp_a[n - 1] = model.pts[n - 1].y;
    model.status = InterpStatus::ok;
}

void fit_least_squares(InterpModel& model, std::size_t ls_degree) noexcept {
    const std::size_t deg = (ls_degree < 1)
        ? 1
        : ((ls_degree > kMaxPolyDegree) ? kMaxPolyDegree : ls_degree);
    model.degree = deg;

    if (model.count < deg + 1) {
        model.status = InterpStatus::too_few_points;
        return;
    }

    const std::size_t m = deg + 1;
    std::array<std::array<double, kMaxPolyDegree + 2>, kMaxPolyDegree + 1> aug{};

    for (std::size_t j = 0; j < m; ++j) {
        for (std::size_t k = 0; k < m; ++k) {
            double sum = 0.0;
            for (std::size_t i = 0; i < model.count; ++i) {
                sum += std::pow(model.pts[i].x, static_cast<double>(j + k));
            }
            aug[j][k] = sum;
        }
        double rhs = 0.0;
        for (std::size_t i = 0; i < model.count; ++i) {
            rhs += std::pow(model.pts[i].x, static_cast<double>(j)) * model.pts[i].y;
        }
        aug[j][m] = rhs;
    }

    // Gaussian elimination with partial pivoting
    for (std::size_t col = 0; col < m; ++col) {
        std::size_t pivot_row = col;
        double max_val = std::fabs(aug[col][col]);
        for (std::size_t r = col + 1; r < m; ++r) {
            const double cand = std::fabs(aug[r][col]);
            if (cand > max_val) {
                max_val = cand;
                pivot_row = r;
            }
        }
        if (max_val <= kPivotEps) {
            model.status = InterpStatus::singular_matrix;
            return;
        }
        if (pivot_row != col) {
            for (std::size_t c = col; c <= m; ++c) {
                const double tmp = aug[col][c];
                aug[col][c] = aug[pivot_row][c];
                aug[pivot_row][c] = tmp;
            }
        }
        for (std::size_t r = col + 1; r < m; ++r) {
            const double factor = aug[r][col] / aug[col][col];
            for (std::size_t c = col; c <= m; ++c) {
                aug[r][c] -= factor * aug[col][c];
            }
        }
    }

    for (std::size_t i = m; i > 0; --i) {
        const std::size_t row = i - 1;
        double sum = aug[row][m];
        for (std::size_t c = row + 1; c < m; ++c) {
            sum -= aug[row][c] * model.ls_coef[c];
        }
        model.ls_coef[row] = sum / aug[row][row];
    }

    // Compute R^2 and RMSE
    double y_mean = 0.0;
    for (std::size_t i = 0; i < model.count; ++i) {
        y_mean += model.pts[i].y;
    }
    y_mean /= static_cast<double>(model.count);

    double ss_res = 0.0;
    double ss_tot = 0.0;
    model.status = InterpStatus::ok;
    for (std::size_t i = 0; i < model.count; ++i) {
        const EvalResult pred = eval_interpolation(model, model.pts[i].x);
        const double err = model.pts[i].y - pred.value;
        const double dev = model.pts[i].y - y_mean;
        ss_res += err * err;
        ss_tot += dev * dev;
    }

    model.rmse = std::sqrt(ss_res / static_cast<double>(model.count));
    if (ss_tot <= 1e-15) {
        model.r_squared = (ss_res <= 1e-15) ? 1.0 : 0.0;
    } else {
        model.r_squared = 1.0 - ss_res / ss_tot;
    }
}

} // namespace

// ---- Public API ----

InterpModel fit_interpolation(
    const DataPoint* pts,
    std::size_t count,
    InterpMethod method,
    std::size_t ls_degree
) noexcept {
    InterpModel model{};
    model.method = method;

    if (pts == nullptr || count > kMaxDataPoints) {
        model.status = InterpStatus::invalid_input;
        return model;
    }

    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(pts[i].x) || !std::isfinite(pts[i].y)) {
            model.status = InterpStatus::invalid_input;
            return model;
        }
        model.pts[i] = pts[i];
    }
    model.count = count;

    switch (method) {
    case InterpMethod::lagrange:
        if (count < 2) {
            model.status = InterpStatus::too_few_points;
            return model;
        }
        if (has_duplicate_x(pts, count)) {
            model.status = InterpStatus::duplicate_x;
            return model;
        }
        model.status = InterpStatus::ok;
        return model;

    case InterpMethod::newton_dd:
        if (count < 2) {
            model.status = InterpStatus::too_few_points;
            return model;
        }
        if (has_duplicate_x(pts, count)) {
            model.status = InterpStatus::duplicate_x;
            return model;
        }
        fit_newton_dd(model);
        return model;

    case InterpMethod::cubic_spline:
        if (count < 3) {
            model.status = InterpStatus::too_few_points;
            return model;
        }
        fit_cubic_spline(model);
        return model;

    case InterpMethod::least_squares:
        fit_least_squares(model, ls_degree);
        return model;
    }

    return model;
}

EvalResult eval_interpolation(const InterpModel& model, double x) noexcept {
    if (!model.ok()) {
        return {0.0, EvalError::syntax_error};
    }
    if (!std::isfinite(x)) {
        return {0.0, EvalError::non_finite};
    }

    double result = 0.0;
    switch (model.method) {
    case InterpMethod::lagrange:
        for (std::size_t i = 0; i < model.count; ++i) {
            double basis = 1.0;
            for (std::size_t j = 0; j < model.count; ++j) {
                if (i != j) {
                    basis *= (x - model.pts[j].x) / (model.pts[i].x - model.pts[j].x);
                }
            }
            result += model.pts[i].y * basis;
        }
        break;

    case InterpMethod::newton_dd: {
        result = model.dd_coef[model.count - 1];
        for (std::size_t i = model.count - 1; i > 0; --i) {
            result = result * (x - model.pts[i - 1].x) + model.dd_coef[i - 1];
        }
        break;
    }

    case InterpMethod::cubic_spline: {
        std::size_t seg = 0;
        if (x >= model.pts[model.count - 1].x) {
            seg = model.count - 2;
        } else if (x > model.pts[0].x) {
            for (std::size_t i = 0; i + 1 < model.count; ++i) {
                if (x >= model.pts[i].x && x <= model.pts[i + 1].x) {
                    seg = i;
                    break;
                }
            }
        }
        const double dx = x - model.pts[seg].x;
        result = ((model.sp_d[seg] * dx + model.sp_c[seg]) * dx + model.sp_b[seg]) * dx + model.sp_a[seg];
        break;
    }

    case InterpMethod::least_squares:
        result = model.ls_coef[model.degree];
        for (std::size_t i = model.degree; i > 0; --i) {
            result = result * x + model.ls_coef[i - 1];
        }
        break;
    }

    if (!std::isfinite(result)) {
        return {0.0, EvalError::non_finite};
    }
    return {result, EvalError::none};
}

const char* interp_method_name(InterpMethod method) noexcept {
    switch (method) {
    case InterpMethod::lagrange:
        return "Lagrange";
    case InterpMethod::newton_dd:
        return "Newton DD";
    case InterpMethod::cubic_spline:
        return "Cubic Spline";
    case InterpMethod::least_squares:
        return "Least Squares";
    }
    return "Unknown";
}

const char* interp_status_message(InterpStatus status) noexcept {
    switch (status) {
    case InterpStatus::ok:
        return "Ready";
    case InterpStatus::too_few_points:
        return "Need more data points";
    case InterpStatus::duplicate_x:
        return "Duplicate x values";
    case InterpStatus::singular_matrix:
        return "Singular normal matrix";
    case InterpStatus::invalid_input:
        return "Invalid data point";
    }
    return "Unknown";
}

} // namespace jnumcalc
