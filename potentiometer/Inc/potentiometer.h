#ifndef BENCH_POTENTIOMETER_H
#define BENCH_POTENTIOMETER_H

#include <stdint.h>

#define POT_ADC_MAX 4095U

extern volatile uint16_t potAdcRaw;

void Potentiometer_Init(void);
void Potentiometer_Update(void);

#endif
