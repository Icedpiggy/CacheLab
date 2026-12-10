# CacheLab 实验报告

林诗航 24300240228

### Part A 缓存模拟器

`addr = | 标签 (t=64-b-s 位) | 组索引 (s 位) | 块偏移 (b 位) |`

直接使用 LRU，求出对应的 `tag`, `set_idx`，为了方便使用 `line_t *set = cache + set_idx * E;`

先扫该组的 tag 检查是否击中；未击中则查有效位为 0 的行；否则将最早加入的行替换；

注意 s + b == 64 的情况，此时 tag 直接记为 0。

### Part B 矩阵转置

我需要知道内存的分布情况来确定优化方案，通过阅读源码得知：

```
static struct {
    int A[256][256]; // 下述称为 a
    int B[256][256];
} mat __attribute__((aligned(4096)));
```

A 与 B（以及 mul 出现的 C）的相同位置对应的组索引是相同的，注意读写时可能产生的冲突。

但是传入的矩阵 `A[N][M]` 的元素占用的空间为 `a ~ a + N*M`，即，对于 `N=M=32`，`a[0:8][:]` 会被 `A[N][M]` 的元素占满。

由于 Part B C 缓存参数均为 `-s 5 -E 1 -b 5`，对于 `N=M=32` 的每 8 行，每 8 个元素为一块，正好占满了 32 个组索引；

但是对于 `N=M=64` （每 4 行占满了 32 个组索引）与 `N=67,M=61` 情况又有不同，因此最好针对它们分别优化。

可以利用 8 个 int 局部变量，读入 `A` 的一块，仅产生 1 次 miss。

通过测试，可以得知实际转置运算之外有大约 6 次额外的 miss。

#### 32 x 32

使用 `8x8` 分块。

```c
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

```

除了读入 A 与写入 B 时的基础 128 + 128 次 miss，在 4 个对角块中读与写的占用的组索引有重合，每一对角块产生 7 次额外 miss（`8x8` 的矩阵块对应 8 个组索引，读入 A 第 0 行过后向 B 的 0~7 行各放一个元素，此时 8 个组索引都对应 B，但是后续读入 A，则占用一个组索引，写入 B 时为此产生一个额外的 miss）

即 `256 + 28 + 6 = 290`，实际测试也为 290。

#### 64 x 64

```c
int a[8];
for (int j = 0; j < 64; j += 4)
    for (int i = 0; i < 64; i += 4)
        for (int x = 0; x < 4; x ++)
        {
            for (int y = 0; y < 4; y ++)
                a[y] = A[i + x][j + y];
            for (int y = 0; y < 4; y ++)
                B[j + y][i + x] = a[y];
        }
```

使用 `4x4` 分块，但是 j 与 i 的顺序需要调换，尽量将缓存打满；

除了读入 A 与写入 B 时的基础 1024 + 512 次 miss，在 8 个 `8x8` 对角块中读与写的占用的组索引有重合，每一 `8x8` 对角块产生 14 次额外 miss（`8x8` 的对角块分为 2 个 `8x4`，每个 `8x4` 贡献 `7` 次额外 miss，`8x4` 对应 4 个组索引，效仿 `32x32` 的分析方法，只有第0行没有额外 miss，其他每一行都有一个）

即 `1536 + 112 + 6 = 1654`，实际测试也为 1654。

#### 67 x 61

由于 `NxM` 个元素在内存上是连续的，且将矩阵长宽补为 4 或 8 的倍数非常昂贵，因此不考虑优化；

按照 `8x8` 分块可正好达到 2000 次 miss 满分线，难以直接估算 miss 数。

### Part C 矩阵乘法

直接使用文档所述做法有 10864 次 miss，目标为 3999 次。

```c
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
```

但发现枚举 y 那一层，访问完 `B[*][j + y]` 过后再访问 `C[*][j + y]`，极易产生额外的 miss，因此考虑用掉 8 个局部变量，将一块缓存的结果存下，事实上经过这个操作，miss 数锐减为 3810。

```c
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
```

还有 8 个局部变量的额度，可以将 A[i][k+z] 存一下，减少同时访问 A 与 B 时造成的 miss，事实上经过这个操作，miss 数锐减为 1906。

```c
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
```

### Bonus 缓存逆向



### 工具使用情况