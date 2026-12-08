#include <stdint.h>
#include "stm32f4xx.h"
#include "clock.h"

volatile uint32_t benchTimeMs;

int SysClock(void)
{
    RCC->CR |= RCC_CR_HSEON; //включение внешнего источника

    for (uint32_t StrtUpTimer = 0U; ;StrtUpTimer++) //проверка его включения через системные флаги
    {
        if ((RCC->CR & RCC_CR_HSERDY) != 0U) break;
        if (StrtUpTimer > 0x1000)
        {
            RCC->CR &= ~RCC_CR_HSEON;
            return 1;
        }
    }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSE;

    for (uint32_t StrtUpTimer2 = 0U; ;StrtUpTimer2++) //проверка его включения через системные флаги
    {
        if ((RCC->CFGR & RCC_CFGR_SWS) == RCC_CFGR_SWS_HSE) break;
        if (StrtUpTimer2 > 0x1000U)
        {
            RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSI;
            return 2;
        }
    }
    SystemCoreClockUpdate();
    return 0;
}
