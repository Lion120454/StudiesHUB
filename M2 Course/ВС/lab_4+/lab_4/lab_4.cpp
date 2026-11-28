#include <stdio.h>
#include <xmmintrin.h>   // SSE (float-операции)

void process_block(const float* A, const float* B, const float* C, float* Y) {
    // 1. Загружаем по 4 float'а из каждого массива
    __m128 vec_A = _mm_loadu_ps(A);   //Загружает 128 бит = 4 float'а из памяти по адресу A в регистр vec_A
    __m128 vec_B = _mm_loadu_ps(B);   //Загружает 128 бит = 4 float'b из памяти по адресу B в регистр vec_B
    __m128 vec_C = _mm_loadu_ps(C);   //Загружает 128 бит = 4 float'c из памяти по адресу C в регистр vec_C

    // 2. Умножаем поэлементно: A * B
    __m128 prod = _mm_mul_ps(vec_A, vec_B); //Поэлементно перемножает 4 пары float'ов:


    // 3. Складываем с C: A * B + C
    __m128 result = _mm_add_ps(prod, vec_C); //Поэлементно складывает
    //result[i] = A[i] * B[i] + C[i]

    // 4. Сохраняем результат
    _mm_storeu_ps(Y, result);
}

int main() {
    float A[4] = { 1.5f, 2.5f, 3.5f, 4.5f };
    float B[4] = { 10.0f, 20.0f, 30.0f, 40.0f };
    float C[4] = { 100.0f, 200.0f, 300.0f, 400.0f };
    float Y[4];

    process_block(A, B, C, Y);

    printf("Y = A * B + C (float, SSE):\n");
    for (int i = 0; i < 4; i++) {
        printf("Y[%d] = %.2f * %.2f + %.2f = %.2f\n",
            i, A[i], B[i], C[i], Y[i]);
    }
    return 0;
}