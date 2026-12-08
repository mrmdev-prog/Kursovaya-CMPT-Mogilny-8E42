#include <stdint.h>
#include "stm32f4xx.h"
#include "button.h"

enum { USER_BUTTON_DEBOUNCE_MS = 30U };

volatile int8_t benchDirection;

void UserButton_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;
    GPIOA->MODER &= ~GPIO_MODER_MODE0;
    GPIOA->PUPDR = (GPIOA->PUPDR & ~GPIO_PUPDR_PUPD0) | GPIO_PUPDR_PUPD0_1;
}

void UserButton_Update(uint32_t nowMs)
{
    // После сброса ждём устойчивого отпускания кнопки перед первым нажатием.
    static uint8_t rawPressed = 1U;
    static uint8_t stablePressed = 1U;
    static uint32_t rawChangedAtMs;
    const uint8_t pressed = (GPIOA->IDR & GPIO_IDR_ID0) != 0U;

    if (pressed != rawPressed)
    {
        rawPressed = pressed;
        rawChangedAtMs = nowMs;
    }

    if (rawPressed == stablePressed || nowMs - rawChangedAtMs < USER_BUTTON_DEBOUNCE_MS)
    {
        return;
    }

    stablePressed = rawPressed;
    if (stablePressed != 0U)
    {
        // Нейтраль → вперёд → назад → нейтраль.
        switch (benchDirection)
        {
            case 0:  benchDirection = 1; break;
            case 1:  benchDirection = -1; break;
            default: benchDirection = 0; break;
        }
    }
}

