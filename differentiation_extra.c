#include "miniai/differentiation_extra.h"

#include <math.h>

static int miniai_is_valid_step_local(double h) {
    return isfinite(h) && (h > 0.0);
}

double miniai_second_derivative_central(miniai_scalar_function f, double x, double h) {
    if (f == NULL || !isfinite(x) || !miniai_is_valid_step_local(h)) {
        return NAN;
    }

    const double x_plus = x + h;
    const double x_minus = x - h;
    if (!isfinite(x_plus) || !isfinite(x_minus)) {
        return NAN;
    }

    const double h_sq = h * h;
    if (!isfinite(h_sq) || h_sq == 0.0) {
        return NAN;
    }

    const double fx_plus = f(x_plus);
    const double fx = f(x);
    const double fx_minus = f(x_minus);
    if (!isfinite(fx_plus) || !isfinite(fx) || !isfinite(fx_minus)) {
        return NAN;
    }

    const double two_fx = 2.0 * fx;
    if (!isfinite(two_fx)) {
        return NAN;
    }

    const double numerator = (fx_plus - two_fx) + fx_minus;
    if (!isfinite(numerator)) {
        return NAN;
    }

    const double result = numerator / h_sq;
    if (!isfinite(result)) {
        return NAN;
    }

    return result;
}