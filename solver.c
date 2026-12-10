/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

void solve(void)
{
    int b = 3, s = 9, E = 1;
    int policy = POLICY_LRU;
    int write_allocate = 0;
    
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    while (b < 7 && cache_load(1 << b)) b++;
    
    cache_flush();
    cache_load(0);
    while (E < 16)
    {
        cache_load(E << 16);
        bool flag = 1;
        for (int i = 0; i < E && flag; i ++)
            flag = cache_load(i << 16);
        if (!flag) break;
        E ++;
    }

    cache_flush();
    
    // 不优的解法
    // for(int i = 0; i < 2; i ++)
    //     for(int j = 0; j < E; j ++)
    //         cache_load(i << b | j << 16);
    // while(s < 9)
    // {
    //     for (int i = 1 << s; i < (1 << (s + 1)); i ++)
    //         for (int j = 0; j < E; j ++)
    //             cache_load(i << b | j << 16);
    //     bool flag = 1;
    //     for (int i = 0; i < (1 << s) && flag; i ++)
    //         for (int j = 0; j < E && flag; j ++)
    //             flag = cache_load(i << b | j << 16);
    //     if (!flag) break;
    //     s ++;
    // }

    for (int i = 0; i < E; i ++) cache_load(1 << (b + s - 1) | i << 17);
    while (s > 1)
    {
        for (int i = 0; i < E; i ++) cache_load(1 << (b + s - 2) | i << 17);
        bool flag = 1;
        for (int i = 0; i < E && flag; i ++)
            flag = cache_load(1 << (b + s - 1) | i << 17);
        if (flag) break;
        s --;
    }

    if (E > 1)
    {
        bool isLRU = 1, isFIFO = 1;
        for (int T = 100; T; T --)
        {
            cache_flush();
            for (int i = 0; i < E; i ++) cache_load(i << 16);
            cache_load(0);
            cache_load(E << 16);
            bool flag = cache_load(0);
            isLRU &= flag, isFIFO &= !flag;
        }
        if(isLRU) policy = POLICY_LRU;
        else if(isFIFO) policy = POLICY_FIFO;
        else policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, write_allocate);
}
