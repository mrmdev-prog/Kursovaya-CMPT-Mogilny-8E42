#ifndef BENCH_BUTTON_H
#define BENCH_BUTTON_H

#include <stdint.h>

extern volatile int8_t benchDirection; // -1 — назад, 0 — нейтраль, 1 — вперёд.

void UserButton_Init(void);
void UserButton_Update(uint32_t nowMs);

#endif
