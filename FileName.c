#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* диапазон случайных значений, которыми заполняется массив */
#define RAND_MIN     (-1000)
#define RAND_MAX_VAL 1000

/* массив такого размера и меньше печатаем целиком */
#define PRINT_LIMIT 50

/* замер считаем точным, если он длится не меньше этого времени (с) */
#define MEASURE_TARGET 0.05

/* предохранитель: больше стольки раз сортировку не повторяем */
#define MAX_REPEATS 1000000

/* ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ==================== */

/* обмен значений двух элементов */
static void swap_int(int* a, int* b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* копия массива */
int* copy_array(int* src, int size) {
    int* dst = (int*)malloc(size * sizeof(int));
    if (dst == NULL) {
        return NULL;
    }
    for (int i = 0; i < size; i++) {
        dst[i] = src[i];
    }
    return dst;
}

/* проверка, что массив отсортирован по возрастанию */
int is_sorted(int* ptr_array, int size) {
    for (int i = 1; i < size; i++) {
        if (ptr_array[i - 1] > ptr_array[i]) {
            return 0;
        }
    }
    return 1;
}

/* печать времени в удобных единицах */
void print_time(double t) {
    if (t < 1e-3) {
        printf("%.3f мкс", t * 1e6);
    }
    else if (t < 1.0) {
        printf("%.3f мс", t * 1e3);
    }
    else {
        printf("%.3f с", t);
    }
}

/* ============ ФУНКЦИИ, ДОБАВЛЯЕМЫЕ ПО ЗАДАНИЮ 2 ============ */

/* формирование массива случайными числами:
   по заданию — int* full_array(int*, int) */
int* full_array(int* ptrarr, int size) {
    for (int i = 0; i < size; i++) {
        ptrarr[i] = RAND_MIN + rand() % (RAND_MAX_VAL - RAND_MIN + 1);
    }
    return ptrarr;
}

/* печать массива:
   по заданию — int put_array(int*, int), возвращает число выведенных элементов */
int put_array(int* ptrarr, int size) {
    for (int i = 0; i < size; i++) {
        printf("%d ", ptrarr[i]);
    }
    printf("\n");
    return size;
}

/* ============ ЗАДАНИЕ 1. АЛГОРИТМЫ СОРТИРОВКИ (int) ============ */

/* а) Пузырьковая сортировка */
void sort_bubble(int* ptrarr, int n) {
    for (int i = 0; i < n - 1; i++) {
        int swapped = 0;
        for (int j = 0; j < n - 1 - i; j++) {
            if (ptrarr[j] > ptrarr[j + 1]) {
                swap_int(&ptrarr[j], &ptrarr[j + 1]);
                swapped = 1;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

/* б) Шейкерная (коктейльная) сортировка */
void sort_kokteil(int* ptrarr, int n) {
    int left = 0;
    int right = n - 1;
    int swapped = 1;

    while (swapped&& left < right) {
        swapped = 0;

        /* проход слева направо: «тяжёлые» элементы уходят вправо */
        for (int i = left; i < right; i++) {
            if (ptrarr[i] > ptrarr[i + 1]) {
                swap_int(&ptrarr[i], &ptrarr[i + 1]);
                swapped = 1;
            }
        }
        right--;

        /* проход справа налево: «лёгкие» элементы уходят влево */
        for (int i = right; i > left; i--) {
            if (ptrarr[i - 1] > ptrarr[i]) {
                swap_int(&ptrarr[i - 1], &ptrarr[i]);
                swapped = 1;
            }
        }
        left++;
    }
}

/* в) Сортировка простым выбором */
void sort_select(int* ptrarr, int n) {
    for (int i = 0; i < n - 1; i++) {
        int min_i = i;
        for (int j = i + 1; j < n; j++) {
            if (ptrarr[j] < ptrarr[min_i]) {
                min_i = j;
            }
        }
        if (min_i != i) {
            swap_int(&ptrarr[i], &ptrarr[min_i]);
        }
    }
}

/* г) Сортировка вставками */
void sort_insert(int* ptrarr, int n) {
    for (int i = 1; i < n; i++) {
        int key = ptrarr[i];
        int j = i - 1;

        while (j >= 0 && ptrarr[j] > key) {
            ptrarr[j + 1] = ptrarr[j];
            j--;
        }
        ptrarr[j + 1] = key;
    }
}

/* ==================== ЗАМЕР ВРЕМЕНИ ==================== */

typedef struct {
    double time;      /* среднее время одной сортировки, с */
    int    repeats;   /* сколько раз сортировали, чтобы точно замерить */
    int    ok;        /* 1 — массив отсортирован, 0 — ошибка */
} sort_result;

sort_result measure_sort(void (*sort_fn)(int*, int), int* src, int size) {
    sort_result res;
    res.time = 0.0;
    res.repeats = 1;
    res.ok = 0;

    int* work = (int*)malloc(size * sizeof(int));
    if (work == NULL) {
        res.time = -1.0;
        res.repeats = 0;
        return res;
    }

    for (;;) {
        clock_t t = clock();
        for (int r = 0; r < res.repeats; r++) {
            memcpy(work, src, size * sizeof(int));   /* исходные данные */
            sort_fn(work, size);
        }
        double elapsed = (double)(clock() - t) / CLOCKS_PER_SEC;

        if (elapsed >= MEASURE_TARGET || res.repeats >= MAX_REPEATS) {
            res.time = elapsed / res.repeats;
            break;
        }
        res.repeats *= 2;
    }

    res.ok = is_sorted(work, size);
    free(work);
    return res;
}

/* отсортированная копия массива — для наглядной печати при малых n */
void show_sorted(void (*sort_fn)(int*, int), int* src, int size) {
    int* work = copy_array(src, size);
    if (work == NULL) {
        return;
    }
    sort_fn(work, size);
    printf("   отсортированный массив: ");
    put_array(work, size);
    free(work);
}

/* ============================= MAIN ============================= */

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    setlocale(LC_ALL, ".UTF-8");
    srand((unsigned)time(NULL));

    printf("=== РАБОТА 17. ЗАДАНИЕ 2 ===\n");
    printf("Программный комплекс для оценки эффективности сортировок\n");
    printf("(для выхода введите размер 0)\n");
    printf("время замеряется несколько раз и усредняется —\n");
    printf("так точнее при малых размерах массива\n\n");

    for (;;) {
        int size;
        printf("Введите размер массива: ");
        if (scanf("%d", &size) != 1) {
            printf("Некорректный ввод. Завершение.\n");
            break;
        }
        if (size == 0) {
            break;
        }
        if (size < 0) {
            printf("Размер должен быть положительным!\n\n");
            continue;
        }

        int* ptrarr = (int*)malloc(size * sizeof(int));
        if (ptrarr == NULL) {
            printf("Ошибка выделения памяти!\n");
            break;
        }

        /* ---- подготовка эксперимента: массив и его печать ---- */
        full_array(ptrarr, size);

        printf("\nИсходный массив: ");
        if (size <= PRINT_LIMIT) {
            put_array(ptrarr, size);
        }
        else {
            printf("%d элементов (полностью не печатаем)\n", size);
        }

        /* ---- а) пузырьковая ---- */
        sort_result rb = measure_sort(sort_bubble, ptrarr, size);
        if (rb.time < 0) { printf("Ошибка выделения памяти!\n"); free(ptrarr); break; }
        printf("\nа) Пузырьковая:  время = ");
        print_time(rb.time);
        printf(" (повторов: %d), проверка: %s\n", rb.repeats, rb.ok ? "да" : "ОШИБКА");
        if (size <= PRINT_LIMIT) { show_sorted(sort_bubble, ptrarr, size); }

        /* ---- б) шейкерная ---- */
        sort_result rk = measure_sort(sort_kokteil, ptrarr, size);
        if (rk.time < 0) { printf("Ошибка выделения памяти!\n"); free(ptrarr); break; }
        printf("\nб) Шейкерная:    время = ");
        print_time(rk.time);
        printf(" (повторов: %d), проверка: %s\n", rk.repeats, rk.ok ? "да" : "ОШИБКА");
        if (size <= PRINT_LIMIT) { show_sorted(sort_kokteil, ptrarr, size); }

        /* ---- в) простой выбор ---- */
        sort_result rs = measure_sort(sort_select, ptrarr, size);
        if (rs.time < 0) { printf("Ошибка выделения памяти!\n"); free(ptrarr); break; }
        printf("\nв) Простой выбор: время = ");
        print_time(rs.time);
        printf(" (повторов: %d), проверка: %s\n", rs.repeats, rs.ok ? "да" : "ОШИБКА");
        if (size <= PRINT_LIMIT) { show_sorted(sort_select, ptrarr, size); }

        /* ---- г) вставками ---- */
        sort_result ri = measure_sort(sort_insert, ptrarr, size);
        if (ri.time < 0) { printf("Ошибка выделения памяти!\n"); free(ptrarr); break; }
        printf("\nг) Вставками:    время = ");
        print_time(ri.time);
        printf(" (повторов: %d), проверка: %s\n", ri.repeats, ri.ok ? "да" : "ОШИБКА");
        if (size <= PRINT_LIMIT) { show_sorted(sort_insert, ptrarr, size); }

        /* ---- сводка эксперимента ---- */
        printf("\n--- Сводка для n = %d ---\n", size);
        printf("  пузырьковая:   "); print_time(rb.time); printf(" (повторов: %d)\n", rb.repeats);
        printf("  шейкерная:     "); print_time(rk.time); printf(" (повторов: %d)\n", rk.repeats);
        printf("  простой выбор: "); print_time(rs.time); printf(" (повторов: %d)\n", rs.repeats);
        printf("  вставками:     "); print_time(ri.time); printf(" (повторов: %d)\n", ri.repeats);

        const char* best = "пузырьковая";
        double best_time = rb.time;
        if (rk.time < best_time) { best_time = rk.time; best = "шейкерная"; }
        if (rs.time < best_time) { best_time = rs.time; best = "простой выбор"; }
        if (ri.time < best_time) { best_time = ri.time; best = "вставками"; }
        printf("  самая быстрая: %s (", best);
        print_time(best_time);
        printf(")\n");

        free(ptrarr);
        printf("\n");
    }

    printf("Программа завершена.\n");
    return 0;
}