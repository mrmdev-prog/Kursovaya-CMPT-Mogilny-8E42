#include "encoder.h"
#include "stm32f4xx.h"

static uint32_t pulsesInWindow;
static uint16_t previousCount;
static uint32_t windowStartMs;
static uint16_t speedRpm;

void Encoder_Init(uint32_t nowMs)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    // PE9 получает сигнал A и передаёт его на вход TIM1_CH1 (AF1).
    GPIOE->AFR[1] &= ~GPIO_AFRH_AFSEL9;
    GPIOE->AFR[1] |= GPIO_AFRH_AFSEL9_0;
    GPIOE->PUPDR &= ~GPIO_PUPDR_PUPD9; // На стенде используется внешний резистор к 3V.
    GPIOE->MODER &= ~GPIO_MODER_MODE9;
    GPIOE->MODER |= GPIO_MODER_MODE9_1;

    RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST;
    TIM1->PSC = 0U;                       // Считать каждый импульс.
    TIM1->ARR = UINT16_MAX;               // После 65535 счётчик переходит в 0.
    TIM1->CCMR1 = TIM_CCMR1_CC1S_0;       // Вход канала 1 подключён к TI1.
    TIM1->CCER = TIM_CCER_CC1E;           // Полярность после сброса — нарастающий фронт.
    TIM1->SMCR = TIM_SMCR_TS_2 | TIM_SMCR_TS_0   // TS = 101: сигнал TI1FP1.
               | TIM_SMCR_SMS;                    // SMS = 111: импульсы тактируют счётчик.
    TIM1->EGR = TIM_EGR_UG;
    DBGMCU->APB2FZ |= DBGMCU_APB2_FZ_DBG_TIM1_STOP; // Пауза с ядром при остановке в GDB.

    previousCount = 0U;
    pulsesInWindow = 0U;
    windowStartMs = nowMs;
    speedRpm = 0U;
    TIM1->CR1 = TIM_CR1_CEN;
}

uint16_t Encoder_Update(uint32_t nowMs)
{
    // Вызывается раз в миллисекунду. Приведение к uint16_t учитывает переход через 65535.
    uint16_t count = (uint16_t)TIM1->CNT;
    uint16_t newPulses = (uint16_t)(count - previousCount);
    previousCount = count;
    pulsesInWindow += newPulses;

    uint32_t elapsedMs = nowMs - windowStartMs;
    if (elapsedMs < 100U)
    {
        return speedRpm;
    }

    // 60 000 мс в минуте. uint64_t сохраняет результат умножения до деления.
    uint64_t rpm = (uint64_t)pulsesInWindow * 60000U / ((uint64_t)ENCODER_PULSES_PER_REV * elapsedMs);
    pulsesInWindow = 0U;
    windowStartMs = nowMs;
    if (rpm > INT16_MAX)
    {
        rpm = INT16_MAX; // Поле скорости в кадре МУИ имеет тип int16_t.
    }
    speedRpm = (uint16_t)rpm;
    return speedRpm;
}
