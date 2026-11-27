#include <math.h>
#include "functions.h"

/*
 * Реализация 2 (libimpl2.so):
 *   Derivative — центральная разностная производная:
 *                f'(A) = (f(A + deltaX) - f(A - deltaX)) / (2 * deltaX),  f = cos;
 *   Square     — фигура «прямоугольный треугольник» (A, B — катеты):
 *                S = A * B / 2.
 */

float Derivative(float A, float deltaX)
{
    return (cosf(A + deltaX) - cosf(A - deltaX)) / (2.0f * deltaX);
}

float Square(float A, float B)
{
    return A * B / 2.0f;
}
