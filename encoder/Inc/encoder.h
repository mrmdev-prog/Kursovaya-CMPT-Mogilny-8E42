#ifndef BENCH_ENCODER_H
#define BENCH_ENCODER_H

#include <stdint.h>

// Измеренное число нарастающих фронтов канала A за один оборот вала.
#define ENCODER_PULSES_PER_REV 11500U

void Encoder_Init(uint32_t nowMs);
uint16_t Encoder_Update(uint32_t nowMs);

#endif
