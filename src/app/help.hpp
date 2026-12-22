#pragma once

#include <array>
#include <cstddef>

#ifndef JNUMCALC_VERSION
#define JNUMCALC_VERSION "0.0.0"
#endif

namespace jnumcalc {

// ---- Help content ----

struct HelpPage {
    const char* title;
    std::array<const char*, 8> lines;
    std::size_t line_count;
};

inline constexpr std::size_t kHelpPageCount = 7;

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
        "3D Surface Grapher",
        {{
            "Tap 3D tab to plot up to 2 surfaces z = f(x, y)",
            "Edit opens keypad with x, y, a, b, c quick keys",
            "Drag: Orbit/Pan XY toggles pad; Origin (0,0) centers",
            "D-Pad pans domain (or moves Trace probe x, y)",
            "Zoom with L/R; X resets camera; A cycles render",
            "Mode toggles Both / Solid / Wire; Y toggles Trace",
            "Drag sliders a, b, c for live LOD surface updates",
            "Slide 3DS 3D depth slider for stereoscopic view",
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
        "Numerical Methods Suite",
        {{
            "Tap NUM tab; tap Mod:... to cycle 5 modules:",
            "Roots, Interp, Calc, LinAlg (Ax=b), ODE (y'=f)",
            "In Roots/Calc/ODE: Edit opens keypad for f(x)",
            "Adjust parameters with -/+ (hold L for 0.1 step)",
            "In LinAlg: D-Pad selects matrix cell; -/+ edits",
            "Press Solve/Compute (or A) to run the method",
            "Y toggles Graph vs Table/Info view where available",
            "D-Pad Up/Down scrolls tables; B returns from Help",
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
    {
        "Credits & About",
        {{
            "3ds-Jnumcalc  -  v" JNUMCALC_VERSION,
            "Created by Jaludex",
            "Built with devkitARM, libctru, citro2d & citro3d",
            "Inspired by Desmos & classic scientific calculators",
            "App License: MIT",
            "3DS Libraries: zlib license (devkitPro)",
            "Repo: github.com/Jaludex/3ds-Jnumcalc",
            "Thanks for testing on Nintendo 3DS & Azahar!",
        }},
        8,
    },
}};

} // namespace jnumcalc
