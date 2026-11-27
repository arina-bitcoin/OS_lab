#ifndef FUNCTIONS_H
#define FUNCTIONS_H

/*
 * Контракты динамических библиотек (вариант 13).
 * Обе реализации (libimpl1.so и libimpl2.so) экспортируют
 * функции с точно такими же сигнатурами.
 */

/* Расчёт производной функции cos(x) в точке A с приращением deltaX. */
float Derivative(float A, float deltaX);

/* Подсчёт площади плоской геометрической фигуры по двум сторонам. */
float Square(float A, float B);

#endif /* FUNCTIONS_H */
