#include <math.h>
#include "functions.h"

/*
 * Реализация 1 (libimpl1.so):
 *   Derivative — правая разностная производная:
 *                f'(A) = (f(A + deltaX) - f(A)) / deltaX,  f = cos;
 *   Square     — фигура «прямоугольник»: S = A * B.
 */

float Derivative(float A, float deltaX)
{
    return (cosf(A + deltaX) - cosf(A)) / deltaX;
}

float Square(float A, float B)
{
    return A * B;
}
