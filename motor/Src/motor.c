#include "motor.h"
#include "stm32f4xx.h"

enum { PWM_HZ = 16000U };

static int8_t activeDirection;

int8_t md13s_direction_sign(void)
{
    if ((GPIOC->ODR & GPIO_ODR_OD8) != 0U)
    {
        return -1;
    }
    return 1;
}

void md13s_init(void)
{
    const uint32_t apb1Code = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;
    uint32_t timerHz = SystemCoreClock;
    if (apb1Code >= 4U)
    {
        // Если APB1 делится, TIM3 получает удвоенную частоту PCLK1.
        timerHz >>= apb1Code - 4U;
    }

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_TIM3RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM3RST;

    TIM3->CR1 = TIM_CR1_ARPE;
    TIM3->PSC = 0U;
    TIM3->ARR = (timerHz + PWM_HZ - 1U) / PWM_HZ - 1U;
    TIM3->CCR1 = 0U;
    TIM3->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0U;
    TIM3->CCER = TIM_CCER_CC1E;

    GPIOC->BSRR = GPIO_BSRR_BR6 | GPIO_BSRR_BR8;
    GPIOC->OTYPER &= ~(GPIO_OTYPER_OT6 | GPIO_OTYPER_OT8);
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(GPIO_PUPDR_PUPD6 | GPIO_PUPDR_PUPD8)) |
                   GPIO_PUPDR_PUPD6_1 | GPIO_PUPDR_PUPD8_1;
    GPIOC->AFR[0] = (GPIOC->AFR[0] & ~GPIO_AFRL_AFSEL6) | GPIO_AFRL_AFSEL6_1; // PC6: AF2.
    GPIOC->MODER = (GPIOC->MODER & ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE8)) |
                   GPIO_MODER_MODE6_1 | GPIO_MODER_MODE8_0; // PC8: DIR.

    activeDirection = 0;
    TIM3->CR1 |= TIM_CR1_CEN;
}

static void md13s_set_duty(uint32_t percent)
{
    if (percent > 100U)
    {
        percent = 100U;
    }
    TIM3->CCR1 = (TIM3->ARR + 1U) * percent / 100U;
}

void md13s_update(uint32_t percent, int8_t direction)
{
    if (direction == 0 || direction != activeDirection)
    {
        md13s_set_duty(0U);
        if (activeDirection != 0)
        {
            // Ждём обновления таймера после записи нуля в буфер CCR1.
            activeDirection = 0;
            TIM3->SR = 0U;
        }
        else if (direction != 0 && percent == 0U && (TIM3->SR & TIM_SR_UIF) != 0U)
        {
            GPIOC->BSRR = direction < 0 ? GPIO_BSRR_BS8 : GPIO_BSRR_BR8;
            activeDirection = direction;
        }
        return;
    }

    md13s_set_duty(percent);
}
