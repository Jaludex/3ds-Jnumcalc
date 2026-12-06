#pragma once

#include <array>
#include <cstddef>

namespace jnumcalc {

// ---- Help content ----

struct HelpPage {
    const char* title;
    std::array<const char*, 8> lines;
    std::size_t line_count;
};

inline constexpr std::size_t kHelpPageCount = 5;

inline constexpr std::array<HelpPage, kHelpPageCount> kHelpPages = {{
    {
        "Scientific Calculator",
        {{
            "7x5 touch keypad + 2nd layer (L/R or 2nd key)",
            "log_a (2nd + log): logb(base, x)  e.g. logb(2, 8) = 3",
            "Comma ',' is on 2nd + '(' for 2-arg functions",
            "S<=>D (or SELECT): toggle exact fraction / decimal",
            "RAD/DEG (or Y): switch angle units for trig",
            "Ans reuses last result; ops after '=' continue Ans",
            "D-Pad Left/Right: move cursor | Up/Down: history",
            "A: evaluate  |  B: DEL  |  X: AC  |  START: exit",
        }},
        8,
    },
    {
        "Interactive Grapher",
        {{
            "Tap CALC / GRAPH tabs to switch modes",
            "Plot up to 4 functions f1..f4 using x and a, b, c",
            "Color square toggles visibility; Edit opens keypad",
            "Drag sliders a, b, c to update curves at 60 FPS",
            "Drag bottom pad or use Circle Pad / D-Pad to pan",
            "Zoom with L/R or -/+ buttons; X resets view",
            "Trace (or Y): inspect (x, f(x)) on active curve",
            "A cycles the active function for Trace",
        }},
        8,
    },
    {
        "Functions & Syntax",
        {{
            "Trig: sin, cos, tan, asin, acos, atan",
            "Logs & Exp: ln, log (base 10), logb(b, x), exp",
            "Other: sqrt, abs, floor, ceil, pow(a, b), n!",
            "Constants: pi, e  |  Scientific notation: 1.5E-3",
            "Implicit multiplication: 2x, 2(x+1), 2sin(pi/2)",
            "Precedence: -x^2 = -(x^2),  2^-3 = 0.125",
            "Fractions: rationals up to denominator 10000",
            "Press B or tap Back to return to previous screen",
        }},
        8,
    },
    {
        "Numerical Methods: Roots",
        {{
            "Tap NUM tab to open Root Finding suite",
            "Methods: Bisection, Fixed-Point g(x), Newton, Secant",
            "Edit sets f(x) or g(x); use x as variable",
            "Adjust a/x0 and b/x1 with -/+ (hold L for 0.1 step)",
            "Tap tol or max to cycle tolerance and iterations",
            "Press Solve (or A) to compute root and table",
            "Table / Graph (or Y) toggles iteration table & plot",
            "D-Pad Up/Down scrolls table; B returns from Help",
        }},
        8,
    },
    {
        "Root Parameters Guide",
        {{
            "Bisection: interval [a, b] where f(a)*f(b) < 0",
            "Fixed-Point: x_{k+1}=g(x_k), x0 = initial guess",
            "Newton: f(x)=0, x0 = initial guess (num. deriv.)",
            "Secant: f(x)=0, x0 & x1 = two initial guesses",
            "tol: target error tolerance (|x_k - x_{k-1}|)",
            "max: max iterations before stopping",
            "Tip: if Newton/Secant diverge, pick closer x0",
            "Tip: Bisection always converges if sign changes",
        }},
        8,
    },
}};

} // namespace jnumcalc
