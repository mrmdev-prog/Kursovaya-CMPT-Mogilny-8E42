#ifndef BENCH_MUI_H
#define BENCH_MUI_H

#include "can_driver.h"

typedef struct
{
    CanFrame frame;
    uint32_t periodMs;
    uint32_t lastQueuedMs;
} BenchMessage;

void ServiceTx(BenchMessage *messages, uint32_t messageCount,
               uint32_t nowMs, int16_t speedRpm, int8_t direction);

#endif
