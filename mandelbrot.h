#pragma once
// ============================================================================
//  mandelbrot.h — Core Mandelbrot set pixel computation
// ============================================================================
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Mandelbrot region in the complex plane
static const double X_MIN = -2.5;
static const double X_MAX = 1.0;
static const double Y_MIN = -1.25;
static const double Y_MAX = 1.25;

// Maximum iteration count for escape-time algorithm
static const int MAX_ITER = 1000;

// ---------------------------------------------------------------------------
//  compute_iterations — standard escape-time Mandelbrot algorithm
//  Returns a smooth (continuous) iteration count for gradient coloring.
// ---------------------------------------------------------------------------
inline double compute_iterations(int px, int py, int width, int height) {
    double x0 = X_MIN + (X_MAX - X_MIN) * px / width;
    double y0 = Y_MIN + (Y_MAX - Y_MIN) * py / height;

    double x = 0.0, y = 0.0;
    int iter = 0;

    while (x * x + y * y <= 4.0 && iter < MAX_ITER) {
        double xtemp = x * x - y * y + x0;
        y = 2.0 * x * y + y0;
        x = xtemp;
        iter++;
    }

    if (iter == MAX_ITER) return (double)MAX_ITER;

    // Smooth (continuous) iteration count for smooth coloring
    double log_zn = log(x * x + y * y) / 2.0;
    double nu = log(log_zn / log(2.0)) / log(2.0);
    return iter + 1.0 - nu;
}

// ---------------------------------------------------------------------------
//  iter_to_color — maps a smooth iteration count to an RGB triplet
//  Uses HSV-based palette with vibrant cycling colors.
// ---------------------------------------------------------------------------
inline void iter_to_color(double iter, unsigned char& r, unsigned char& g, unsigned char& b) {
    if (iter >= MAX_ITER) {
        r = g = b = 0;  // Interior of the set is black
        return;
    }

    // Map iteration to hue (0..1), cycling through the palette
    double t = iter / MAX_ITER;

    // Use a multi-wave color mapping for rich, vibrant gradients
    double hue = fmod(t * 6.0 + 0.7, 1.0);
    double saturation = 0.85;
    double value = (iter < MAX_ITER) ? 1.0 : 0.0;

    // Boost contrast for low iteration counts
    value = pow(t, 0.35);
    if (value > 1.0) value = 1.0;

    // HSV to RGB conversion
    int hi = (int)(hue * 6.0);
    double f = hue * 6.0 - hi;
    double p = value * (1.0 - saturation);
    double q = value * (1.0 - f * saturation);
    double v = value * (1.0 - (1.0 - f) * saturation);

    double rd, gd, bd;
    switch (hi % 6) {
        case 0: rd = value; gd = v;     bd = p;     break;
        case 1: rd = q;     gd = value; bd = p;     break;
        case 2: rd = p;     gd = value; bd = v;     break;
        case 3: rd = p;     gd = q;     bd = value; break;
        case 4: rd = v;     gd = p;     bd = value; break;
        case 5: rd = value; gd = p;     bd = q;     break;
        default: rd = gd = bd = 0.0; break;
    }

    r = (unsigned char)(rd * 255.0);
    g = (unsigned char)(gd * 255.0);
    b = (unsigned char)(bd * 255.0);
}

// ---------------------------------------------------------------------------
//  compute_row — compute all pixels for a single row into an RGB buffer
//  buffer must be pre-allocated with at least width*3 bytes.
// ---------------------------------------------------------------------------
inline void compute_row(int row, int width, int height, unsigned char* buffer) {
    for (int px = 0; px < width; px++) {
        double iter = compute_iterations(px, row, width, height);
        iter_to_color(iter, buffer[px * 3], buffer[px * 3 + 1], buffer[px * 3 + 2]);
    }
}
