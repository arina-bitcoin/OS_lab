# DAG Job Scheduler

Курсовой проект по дисциплине «Операционные системы», вариант 33
(YAML + Barrier). Язык: C11.

Планировщик читает граф задач из YAML, проверяет его корректность и
выполняет задачи параллельно в потоках pthread с ограничением
`max_parallel_jobs`, поддержкой именованных барьеров и остановкой всего
DAG при ошибке любой задачи.

## Зависимости

- C11-компилятор с поддержкой POSIX (Clang или GCC)
- CMake >= 3.16

Внешние библиотеки не требуются. Парсер поддерживает используемый в проекте
поднабор YAML: скалярные поля, строки в кавычках, комментарии, блочные и
встроенные списки зависимостей.

macOS: `brew install cmake`
Debian/Ubuntu: `apt install build-essential cmake`

## Сборка и запуск

```bash
mkdir -p build && cd build
cmake ..
make
./dag_scheduler ../config/example.yaml
```

## Тесты

```bash
cd build
ctest --output-on-failure
```

## Формат конфигурации

```yaml
max_parallel_jobs: 3

jobs:
  - id: job_1
    type: sleep          # sleep | write | fail
    duration: 1000       # мс, обязательно для sleep
  - id: job_3
    type: write
    message: "text"      # обязательно для write
    depends_on: [job_1]
    barrier: group_1     # необязательно
```

## Семантика барьера

Задача, зависящая от участника барьера, не стартует, пока не завершатся
**все** задачи этого барьера. Зависимость между участниками одного
барьера ожидания барьера не требует.

## Коды возврата

0 - успех; 1 - аргументы; 2 - ошибка конфига/графа; 3 - ошибка
выполнения.

Подробности: [docs/architecture.md](docs/architecture.md).
