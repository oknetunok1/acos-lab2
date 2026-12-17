# Готовая сборка для Windows

В папке лежат `search_tests.exe` и `search_benchmark.exe` для 64-битной Windows. Сборка сделана через GCC с оптимизацией `-O2` и статической линковкой библиотек GCC.

Из корня репозитория в PowerShell запустите тесты и короткий замер:

```powershell
& .\acos-build\search_tests.exe
& .\acos-build\search_benchmark.exe results/quick.csv 2 1000000 --threads 2 4 8
```

Вторая команда измеряет поиск на строке в миллион байт по два раза для каждой конфигурации и сохраняет результат в `results/quick.csv`.

## Что открыть для разбора кода

- [Код поиска](../src/substring_search.cpp) — общий цикл сравнения, распределение диапазонов, запуск потоков и `join()`.
- [Тесты](../tests/substring_search_tests.cpp) — короткие примеры с ожидаемыми ответами.
- [Бенчмарк](../src/benchmark.cpp) — генерация текста, измерение времени и запись CSV.
- [Замеры](../results/benchmark.csv) и [графики](../results/plots) — результаты полной серии.
