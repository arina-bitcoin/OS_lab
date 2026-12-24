#include <stdio.h>
#include "functions.h"

int main(void)
{
    char line[256];

    printf("Программа №1 (линковка на этапе компиляции, библиотека libimpl1.so)\n");
    printf("Команды: \"1 A dX\" - производная cos(x) в точке A;  \"2 A B\" - площадь фигуры\n");

    while (fgets(line, sizeof(line), stdin) != NULL) {
        int cmd;
        if (sscanf(line, "%d", &cmd) != 1) {
            printf("Ошибка: ожидается номер команды (1 или 2)\n");
            continue;
        }

        if (cmd == 1) {
            float a, dx;
            if (sscanf(line, "%d %f %f", &cmd, &a, &dx) != 3) {
                printf("Ошибка: команда 1 требует два аргумента\n");
                continue;
            }
            printf("Derivative(%g, %g) = %f\n", (double)a, (double)dx,
                   (double)Derivative(a, dx));
        } else if (cmd == 2) {
            float a, b;
            if (sscanf(line, "%d %f %f", &cmd, &a, &b) != 3) {
                printf("Ошибка: команда 2 требует два аргумента\n");
                continue;
            }
            printf("Square(%g, %g) = %f\n", (double)a, (double)b,
                   (double)Square(a, b));
        } else {
            printf("Неизвестная команда: %d (допустимы 1 и 2)\n", cmd);
        }
    }

    return 0;
}
