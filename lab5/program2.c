#include <dlfcn.h>
#include <stdio.h>
#include "functions.h"

/*
 * Программа №2: загрузка динамических библиотек во время исполнения
 * через интерфейс ОС (dlopen/dlsym/dlclose). Библиотеки загружаются
 * по ОТНОСИТЕЛЬНЫМ путям ("./libimpl1.so", "./libimpl2.so"), программа
 * при сборке не линкуется ни с одной из них.
 *
 * Формат ввода:
 *   "0"          — переключить реализацию контрактов на другую библиотеку;
 *   "1 A deltaX" — вызов Derivative(A, deltaX);
 *   "2 A B"      — вызов Square(A, B).
 */

typedef float (*derivative_fn)(float, float);
typedef float (*square_fn)(float, float);

static void         *g_handle = NULL;
static int           g_current = 0; /* номер текущей реализации: 1 или 2 */
static derivative_fn g_derivative = NULL;
static square_fn     g_square = NULL;

static const char *library_path(int n)
{
    return (n == 1) ? "./libimpl1.so" : "./libimpl2.so";
}

/*
 * Загружает библиотеку n и получает адреса функций контракта.
 * Новая библиотека загружается ПЕРЕД освобождением старой: при ошибке
 * dlopen/dlsym предыдущая реализация остаётся рабочей.
 */
static int load_implementation(int n)
{
    void *handle = dlopen(library_path(n), RTLD_NOW);
    if (handle == NULL) {
        fprintf(stderr, "dlopen(\"%s\"): %s\n", library_path(n), dlerror());
        return -1;
    }

    dlerror(); /* сбросить предыдущую ошибку */
    derivative_fn derivative = (derivative_fn)dlsym(handle, "Derivative");
    const char *err = dlerror();
    if (err != NULL) {
        fprintf(stderr, "dlsym(\"Derivative\"): %s\n", err);
        dlclose(handle);
        return -1;
    }

    dlerror();
    square_fn square = (square_fn)dlsym(handle, "Square");
    err = dlerror();
    if (err != NULL) {
        fprintf(stderr, "dlsym(\"Square\"): %s\n", err);
        dlclose(handle);
        return -1;
    }

    if (g_handle != NULL && dlclose(g_handle) != 0) {
        fprintf(stderr, "dlclose: %s\n", dlerror());
    }

    g_handle = handle;
    g_derivative = derivative;
    g_square = square;
    g_current = n;
    printf("Загружена реализация %d (%s)\n", n, library_path(n));
    return 0;
}

int main(void)
{
    char line[256];

    printf("Программа №2 (загрузка библиотек во время исполнения)\n");
    printf("Команды: \"0\" - смена реализации;  \"1 A dX\" - производная cos(x) в точке A;  \"2 A B\" - площадь фигуры\n");

    if (load_implementation(1) != 0) {
        return 1;
    }

    while (fgets(line, sizeof(line), stdin) != NULL) {
        int cmd;
        if (sscanf(line, "%d", &cmd) != 1) {
            printf("Ошибка: ожидается номер команды (0, 1 или 2)\n");
            continue;
        }

        if (cmd == 0) {
            int next = (g_current == 1) ? 2 : 1;
            if (load_implementation(next) != 0) {
                printf("Не удалось переключиться на реализацию %d\n", next);
            } else {
                printf("Переключено на реализацию %d\n", next);
            }
        } else if (cmd == 1) {
            float a, dx;
            if (sscanf(line, "%d %f %f", &cmd, &a, &dx) != 3) {
                printf("Ошибка: команда 1 требует два аргумента\n");
                continue;
            }
            if (g_derivative == NULL) {
                printf("Ошибка: нет загруженной реализации Derivative\n");
                continue;
            }
            printf("Derivative(%g, %g) = %f\n", (double)a, (double)dx,
                   (double)g_derivative(a, dx));
        } else if (cmd == 2) {
            float a, b;
            if (sscanf(line, "%d %f %f", &cmd, &a, &b) != 3) {
                printf("Ошибка: команда 2 требует два аргумента\n");
                continue;
            }
            if (g_square == NULL) {
                printf("Ошибка: нет загруженной реализации Square\n");
                continue;
            }
            printf("Square(%g, %g) = %f\n", (double)a, (double)b,
                   (double)g_square(a, b));
        } else {
            printf("Неизвестная команда: %d (допустимы 0, 1 и 2)\n", cmd);
        }
    }

    if (g_handle != NULL) {
        dlclose(g_handle);
    }
    return 0;
}
