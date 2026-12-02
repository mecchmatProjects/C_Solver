#include "miniai/differentiation_extra.h"

#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>

static int near_tol(double actual, double expected, double abs_tol, double rel_tol) {
    if (!isfinite(actual) || !isfinite(expected)) {
        return 0;
    }
    const double diff = fabs(actual - expected);
    const double scale = fmax(fabs(actual), fabs(expected));
    return diff <= abs_tol + rel_tol * scale;
}

static double fn_x2(double x) {
    return x * x;
}

static double fn_x3(double x) {
    return x * x * x;
}

static double fn_exp(double x) {
    return exp(x);
}

static double fn_returns_nan(double x) {
    (void)x;
    return NAN;
}

static double fn_returns_inf(double x) {
    (void)x;
    return INFINITY;
}

static void test_quadratic(void) {
    const double d0 = miniai_second_derivative_central(fn_x2, 0.0, 1e-4);
    const double d2 = miniai_second_derivative_central(fn_x2, 2.0, 1e-4);
    assert(near_tol(d0, 2.0, 1e-7, 1e-7));
    assert(near_tol(d2, 2.0, 1e-7, 1e-7));
}

static void test_cubic(void) {
    const double d1 = miniai_second_derivative_central(fn_x3, 1.0, 1e-4);
    assert(near_tol(d1, 6.0, 1e-7, 1e-7));
}

static void test_exponential(void) {
    const double points[] = {-1.0, 0.0, 1.0, 2.0};
    for (size_t i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
        const double x = points[i];
        const double approx = miniai_second_derivative_central(fn_exp, x, 1e-4);
        assert(near_tol(approx, exp(x), 1e-7, 1e-7));
    }
}

static void test_invalid_inputs_and_overflow(void) {
    assert(isnan(miniai_second_derivative_central(NULL, 1.0, 1e-4)));
    assert(isnan(miniai_second_derivative_central(fn_x2, 1.0, 0.0)));
    assert(isnan(miniai_second_derivative_central(fn_x2, 1.0, -1e-4)));
    assert(isnan(miniai_second_derivative_central(fn_x2, 1.0, NAN)));
    assert(isnan(miniai_second_derivative_central(fn_x2, 1.0, INFINITY)));
    assert(isnan(miniai_second_derivative_central(fn_x2, NAN, 1e-4)));
    assert(isnan(miniai_second_derivative_central(fn_x2, INFINITY, 1e-4)));

    /* Нечислові значення з callback */
    assert(isnan(miniai_second_derivative_central(fn_returns_nan, 1.0, 1e-4)));
    assert(isnan(miniai_second_derivative_central(fn_returns_inf, 1.0, 1e-4)));

    /* Overflow у x ± h та h^2 / underflow h^2 */
    assert(isnan(miniai_second_derivative_central(fn_x2, DBL_MAX, 1.0)));
    assert(isnan(miniai_second_derivative_central(fn_x2, -DBL_MAX, 1.0)));
    assert(isnan(miniai_second_derivative_central(fn_x2, 1.0, 1e200)));
    assert(isnan(miniai_second_derivative_central(fn_x2, 1.0, 1e-200)));

    /* Проміжний overflow при обчисленні чисельника */
    assert(isnan(miniai_second_derivative_central(fn_exp, 709.78, 1.0)));
}

static void test_step_sweep_and_cancellation(void) {
    const double steps[] = {1e-1, 1e-2, 1e-3, 1e-4, 1e-5, 1e-6, 1e-7, 1e-8, 1e-9};
    const size_t n = sizeof(steps) / sizeof(steps[0]);
    const double x = 1.0;
    const double exact = exp(x);

    double err_at_1e_4 = 0.0;
    double err_at_1e_8 = 0.0;

    printf("\nStep analysis for f(x) = exp(x) at x = %.1f (exact = %.12f):\n", x, exact);
    printf("%-12s | %-18s | %-14s | %-14s\n", "h", "approx", "abs_error", "rel_error");
    printf("------------------------------------------------------------------\n");

    for (size_t i = 0; i < n; ++i) {
        const double h = steps[i];
        const double approx = miniai_second_derivative_central(fn_exp, x, h);
        assert(isfinite(approx));

        const double abs_err = fabs(approx - exact);
        const double rel_err = abs_err / fabs(exact);
        printf("%-12.1e | %-18.12f | %-14.6e | %-14.6e\n", h, approx, abs_err, rel_err);

        if (i == 3) { /* h = 1e-4 */
            err_at_1e_4 = abs_err;
        }
        if (i == 7) { /* h = 1e-8 */
            err_at_1e_8 = abs_err;
        }
    }

    /* Підтвердження, що надто малий крок (1e-8) погіршує результат через cancellation */
    assert(err_at_1e_8 > err_at_1e_4);
}

int main(void) {
    test_quadratic();
    test_cubic();
    test_exponential();
    test_invalid_inputs_and_overflow();
    test_step_sweep_and_cancellation();
    printf("\nAll B11 second derivative tests passed!\n");
    return 0;
}