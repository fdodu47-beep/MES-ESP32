/* Minimal-math.h für den WebAssembly-Build der Vorschau (Funktionen aus JavaScript) */
#pragma once
#define IMP(n) __attribute__((import_module("env"), import_name(n)))
IMP("exp") double js_exp(double);
IMP("pow") double js_pow(double, double);
IMP("log") double js_log(double);
IMP("sin") double js_sin(double);
IMP("cos") double js_cos(double);
IMP("tan") double js_tan(double);
static inline float expf(float x) { return (float)js_exp(x); }
static inline float exp2f(float x) { return (float)js_pow(2.0, x); }
static inline float powf(float a, float b) { return (float)js_pow(a, b); }
static inline float logf(float x) { return (float)js_log(x); }
static inline float sinf(float x) { return (float)js_sin(x); }
static inline float cosf(float x) { return (float)js_cos(x); }
static inline float tanf(float x) { return (float)js_tan(x); }
static inline float fabsf(float x) { return __builtin_fabsf(x); }
static inline double fabs(double x) { return __builtin_fabs(x); }
static inline float floorf(float x) { return __builtin_floorf(x); }
static inline float sqrtf(float x) { return __builtin_sqrtf(x); }
static inline float fminf(float a, float b) { return a < b ? a : b; }
static inline float fmaxf(float a, float b) { return a > b ? a : b; }
static inline float roundf(float x) { return x < 0 ? -__builtin_floorf(-x + 0.5f) : __builtin_floorf(x + 0.5f); }
static inline long lroundf(float x) { return (long)roundf(x); }
