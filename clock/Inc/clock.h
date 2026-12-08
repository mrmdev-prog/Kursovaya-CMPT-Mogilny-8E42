#ifndef BENCH_CLOCK_H
#define BENCH_CLOCK_H

#include <stdint.h>

#define BOARD_HSE_HZ 8000000U

extern volatile uint32_t benchTimeMs;

// 0 — переход на HSE выполнен, 1 — HSE не готов, 2 — переключение не подтверждено.
int SysClock(void);

#endif
