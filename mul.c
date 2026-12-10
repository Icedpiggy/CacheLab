/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int a[8], s[8];

    for (int i = 0; i < N; i ++)
        for (int j = 0; j < N; j ++)
            C[i][j] = 0;
    
    for (int k = 0; k < M; k += 8)
        for (int j = 0; j < N; j += 8)
            for (int i = 0; i < N; i ++)
            {
                for (int y = 0; y < 8 && j + y < N; y ++)
                    s[y] = 0;
                for (int z = 0; z < 8 && k + z < M; z ++)
                    a[z] = A[i][k + z];
                for (int z = 0; z < 8 && k + z < M; z ++)
                    for (int y = 0; y < 8 && j + y < N; y ++)
                        s[y] += a[z] * B[k + z][j + y];
                for (int y = 0; y < 8 && j + y < N; y ++)
                    C[i][j + y] += s[y];
            }
                
}

char mul_blocking_store8_desc[] = "Blocking Store 8";
void mul_blocking_store8(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int s[8];

    for (int i = 0; i < N; i ++)
        for (int j = 0; j < N; j ++)
            C[i][j] = 0;
    
    for (int k = 0; k < M; k += 8)
        for (int j = 0; j < N; j += 8)
            for (int i = 0; i < N; i ++)
            {
                for (int y = 0; y < 8 && j + y < N; y ++)
                    s[y] = 0;
                for (int y = 0; y < 8 && j + y < N; y ++)
                    for (int z = 0; z < 8 && k + z < M; z ++)
                        s[y] += A[i][k + z] * B[k + z][j + y];
                for (int y = 0; y < 8 && j + y < N; y ++)
                    C[i][j + y] += s[y];
            }
                
}

char mul_blocking_baseline_desc[] = "Blocking Baseline";
void mul_blocking_baseline(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    const int Bsize = 8;
    int sum = 0;

    for (int i = 0; i < N; i ++)
        for (int j = 0; j < N; j ++)
            C[i][j] = 0;
    
    for (int k = 0; k < M; k += Bsize)
        for (int j = 0; j < N; j += Bsize)
            for (int i = 0; i < N; i ++)
                for (int y = 0; y < Bsize && j + y < N; y ++)
                {
                    sum = 0;
                    for (int z = 0; z < Bsize && k + z < M; z ++)
                        sum += A[i][k + z] * B[k + z][j + y];
                    C[i][j + y] += sum;
                }
}


char mul_ikj_baseline_desc[] = "ikj Baseline";
void mul_ikj_baseline(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    for (int i = 0; i < N; i ++)
        for (int j = 0; j < N; j ++)
            C[i][j] = 0;
    for (int i = 0; i < N; i ++)
        for (int k = 0; k < M; k ++)
            for (int j = 0; j < N; j ++)
                C[i][j] += A[i][k] * B[k][j];
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int tmp;

    for (int i = 0; i < N; i ++) {
        for (int j = 0; j < N; j ++) {
            tmp = 0;
            for (int k = 0; k < M; k ++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    registerMulFunction(mul_blocking_store8, mul_blocking_store8_desc);

    registerMulFunction(mul_blocking_baseline, mul_blocking_baseline_desc);

    registerMulFunction(mul_ikj_baseline, mul_ikj_baseline_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
