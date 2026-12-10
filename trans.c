/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    if (N == 64 && M == 64)
    {
        for (int i = 0; i < 64; i += 8)
            for (int j = 0; j < 64; j += 8)
            {
                for (int x = 0; x < 4; x ++)
                {
                    int a0 = A[i + x][j + 0], a1 = A[i + x][j + 1];
                    int a2 = A[i + x][j + 2], a3 = A[i + x][j + 3];
                    int a4 = A[i + x][j + 4], a5 = A[i + x][j + 5];
                    int a6 = A[i + x][j + 6], a7 = A[i + x][j + 7];

                    B[j + 0][i + x] = a0; B[j + 1][i + x] = a1;
                    B[j + 2][i + x] = a2; B[j + 3][i + x] = a3;

                    B[j + 0][i + x + 4] = a4; B[j + 1][i + x + 4] = a5;
                    B[j + 2][i + x + 4] = a6; B[j + 3][i + x + 4] = a7;
                }

                for (int y = 0; y < 4; y ++)
                {
                    int a0 = A[i + 4][j + y], a1 = A[i + 5][j + y];
                    int a2 = A[i + 6][j + y], a3 = A[i + 7][j + y];
                    int b0 = B[j + y][i + 4], b1 = B[j + y][i + 5];
                    int b2 = B[j + y][i + 6], b3 = B[j + y][i + 7];

                    B[j + y][i + 4] = a0; B[j + y][i + 5] = a1;
                    B[j + y][i + 6] = a2; B[j + y][i + 7] = a3;

                    B[j + y + 4][i + 0] = b0; B[j + y + 4][i + 1] = b1;
                    B[j + y + 4][i + 2] = b2; B[j + y + 4][i + 3] = b3;
                }

                for (int y = 0; y < 4; y ++)
                {
                    int a0 = A[i + 4 + y][j + 4], a1 = A[i + 4 + y][j + 5];
                    int a2 = A[i + 4 + y][j + 6], a3 = A[i + 4 + y][j + 7];

                    B[j + 4][i + 4 + y] = a0; B[j + 5][i + 4 + y] = a1;
                    B[j + 6][i + 4 + y] = a2; B[j + 7][i + 4 + y] = a3;
                }
            }
    }
    else if (N == M)
    {
        int a[8];

        for (int i = 0; i < N; i += 8)
            for (int j = 0; j < M; j += 8)
                for (int x = 0; x < 8 && i + x < N; x ++)
                {
                    for (int y = 0; y < 8 && j + y < M; y ++)
                        a[y] = A[i + x][j + y];
                    for (int y = 0; y < 8 && j + y < M; y ++)
                        B[j + y][i + x] = a[y];
                }
    }
    else
    {
        int a[8];

        for (int j = 0; j < M; j += 16)
            for (int i = 0; i < N; i += 16)
                for (int x = 0; x < 16 && i + x < N; x ++)
                    for (int half = 0; half < 2; half ++)
                    {
                        int base = j + half * 8;
                        if (base >= M)
                            break;
                        for (int y = 0; y < 8 && base + y < M; y ++)
                            a[y] = A[i + x][base + y];
                        for (int y = 0; y < 8 && base + y < M; y ++)
                            B[base + y][i + x] = a[y];
                    }
    }
}

char transpose_original_desc[] = "Original transpose";
void transpose_original(int M, int N, int A[N][M], int B[M][N])
{
    int a[8];

    if (N == 64 && M == 64)
    {
        for (int j = 0; j < 64; j += 4)
            for (int i = 0; i < 64; i += 4)
                for (int x = 0; x < 4; x ++)
                {
                    for (int y = 0; y < 4; y ++)
                        a[y] = A[i + x][j + y];
                    for (int y = 0; y < 4; y ++)
                        B[j + y][i + x] = a[y];
                }
    }
    else
    {
        for (int i = 0; i < N; i += 8)
            for (int j = 0; j < M; j += 8)
                for (int x = 0; x < 8 && i + x < N; x ++)
                {
                    for (int y = 0; y < 8 && j + y < M; y ++)
                        a[y] = A[i + x][j + y];
                    for (int y = 0; y < 8 && j + y < M; y ++)
                        B[j + y][i + x] = a[y];
                }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < M; j++) {
            B[j][i] = A[i][j];
        }
    }
}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(transpose_original, transpose_original_desc);
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

