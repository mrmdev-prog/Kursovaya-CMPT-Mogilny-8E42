#ifndef BENCH_MOTOR_H
#define BENCH_MOTOR_H

#include <stdint.h>

// Запускает TIM3 с нулевым заполнением ШИМ.
void md13s_init(void);

// percent — заполнение от 0 до 100, direction — назад (-1), нейтраль (0) или вперёд (1).
void md13s_update(uint32_t percent, int8_t direction);

// Знак по выходу DIR драйвера. Один канал энкодера позволяет измерить только модуль.
int8_t md13s_direction_sign(void);

#endif
