#include <iostream>
#include <cstdlib>
#include <ctime>
#include <chrono>
using namespace std;
using namespace chrono;

int main() {
    setlocale(LC_ALL, "rus");
    const int N = 160;            // Размер массивов
    const int REPEAT = 100000;    // Число повторов для измеримого времени выполнения

    unsigned char  A[N];          // Первый массив байт
    unsigned char  B[N];          // Второй массив байт
    unsigned short C[N];          // Массив 16-битных слов
    unsigned short Y_mmx[N] = { 0 };  // Результат вычислений через MMX (16 бит)
    unsigned int Y_ref[N] = { 0 };  // Эталонный результат на чистом C++ (32 бита)

    // Рандомное заполнение
    srand((unsigned)time(nullptr));
    for (int i = 0; i < N; i++) {
        A[i] = rand() ;       // Значения 0..15 — гарантируют, что произведение поместится в 16 бит
        B[i] = rand() ;       // Значения 0..15 — аналогично
        int maxC = 65535 - (int)A[i] * (int)B[i]; // Подбираем C так, чтобы A[i]*B[i] + C[i] не выходило за пределы 65535 (максимум для unsigned short)
        C[i] = (unsigned short)(rand() % (maxC + 1));
    }

    auto t0 = high_resolution_clock::now(); // Засекаем время начала MMX-вычислений

    for (int rep = 0; rep < REPEAT; rep++) {
        __asm {
            lea  esi, [A]; // esi->массив A(байты)
            lea  edi, [B]; // edi->массив B(байты)
            lea  edx, [C]; // edx->массив C(16 - битные слова)
            lea  ebx, [Y_mmx]; // ebx->массив результатов Y_mmx
            mov  ecx, N; // ecx = N(количество элементов)
            shr  ecx, 2; // логический сдвиг вправо на 2 бита = деление на 4.

            pxor mm7, mm7; // побитовое исключающее ИЛИ  mm7 = 0 (нужен для распаковки байт в слова)

            process_loop:
            ; //Загружаем по 4 байта из A и B в младшие части mm0 и mm1
                movd mm0, dword ptr[esi] //Загружает 4 байта из A {A0}{A1}{A2}{A3}
                movd mm1, dword ptr[edi] //Загружает 4 байта из B

                punpcklbw mm0, mm7 // Распаковываем байты в 16 - битные слова {A0*B0+C0}00{A1*B1}00{A2}00{A3}00
                punpcklbw mm1, mm7 // Распаковываем байты в 16 - битные слова 

                pmullw mm0, mm1 // Поэлементное умножение 4 пар 16 - битных слов : mm0 = A[i] * B[i] для 4 элементов

                movq mm1, qword ptr[edx] // Загружает 4 байта из C

                paddw mm0, mm1 // Поэлементное сложение : mm0 = A[i] * B[i] + C[i]

                movq qword ptr[ebx], mm0 // Сохраняем 4 результата(по 16 бит) в Y_mmx

                // Продвигаем указатели : A, B — по 4 байта; C, Y_mmx — по 8 байт(4 слова)
                add  esi, 4
                add  edi, 4
                add  edx, 8
                add  ebx, 8

                // Уменьшаем счётчик и повторяем, пока не обработаем все N / 4 групп
                dec  ecx // ecx -= 1
                jnz  process_loop

                emms // Очищаем состояние MMX
        }
    }

    // Засекаем время окончания MMX-вычислений
    auto t1 = high_resolution_clock::now();

    // ---- Эталонный расчёт без MMX: тоже многократно ----
    // Обычный скалярный цикл на C++ для сравнения производительности и корректности
    for (int rep = 0; rep < REPEAT; rep++) {
        for (int i = 0; i < N; i++) {
            // Приводим к unsigned int, чтобы избежать переполнения при умножении
            Y_ref[i] = (unsigned int)A[i] * (unsigned int)B[i] + (unsigned int)C[i];
        }
    }

    // Засекаем время окончания эталонных вычислений
    auto t2 = high_resolution_clock::now();

    // ---- Вывод результатов в виде таблицы ----
    cout << " i      A       B         C      Y_MMX     Y_C++    совпадает?\n";
    cout << "--------------------------------------------------------------\n";
    bool allMatch = true;   // Флаг: все ли результаты совпали
    for (int i = 0; i < N; i++) {
        // Сравниваем результат MMX (16 бит) с эталонным (32 бита)
        bool match = (Y_mmx[i] == Y_ref[i]);
        allMatch = allMatch && match;

        cout << " " << i+1 << "\t"
            << (int)A[i] << "\t"          // (int) — чтобы вывелось число, а не символ
            << (int)B[i] << "\t"
            << C[i] << "\t"
            << Y_mmx[i] << "\t  "
            << Y_ref[i] << "\t  "
            << (match ? "    да" : "    НЕТ") << "\n";
    }
    cout << (allMatch ? "\nВсе результаты совпадают.\n"
        : "\nЕсть несовпадения!\n");

    // ---- Вывод времени выполнения (в секундах) ----
    double time_MMX = duration<double>(t1 - t0).count();   // Время MMX-версии
    double time_C = duration<double>(t2 - t1).count();   // Время C++-версии
    double total = duration<double>(t2 - t0).count();   // Общее время

    cout << "\nЧисло повторов: " << REPEAT << "\n";
    cout << "Время MMX   : " << time_MMX << " с  ("
        << time_MMX / REPEAT * 1e6 << " мкс/прогон)\n";   // Перевод в микросекунды на прогон
    cout << "Время C++   : " << time_C << " с  ("
        << time_C / REPEAT * 1e6 << " мкс/прогон)\n";
    cout << "Общее время : " << total << " с\n";

    return 0;
}