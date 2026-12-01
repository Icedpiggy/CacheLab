# CacheLab 实验报告

林诗航 24300240228

### Part A 缓存模拟器

`addr = | 标签 (t=64-b-s 位) | 组索引 (s 位) | 块偏移 (b 位) |`

直接使用 LRU，求出对应的 `tag`, `set_idx`，为了方便使用 `line_t *set = cache + set_idx * E;`

先扫该组的 tag 检查是否击中；未击中则查有效位为 0 的行；否则将最早加入的行替换；

注意 s + b == 64 的情况，此时 tag 直接记为 0。

### Part B 矩阵转置

### Part C 矩阵乘法

### Bonus 缓存逆向

### 工具使用情况