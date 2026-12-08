#include "stm32f4xx.h"
#include "potentiometer.h"

volatile uint16_t potAdcRaw;

void Potentiometer_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    // Читаем регистры после включения тактирования перед обращением к блокам.
    (void)RCC->AHB1ENR;
    (void)RCC->APB2ENR;

    GPIOA->MODER |= GPIO_MODER_MODE1; // PA1 в аналоговом режиме.
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD1;

    ADC1->CR2 = 0U;
    ADC->CCR &= ~ADC_CCR_ADCPRE; // Частота АЦП равна PCLK2 / 2.
    ADC1->CR1 = 0U; // 12 бит.
    ADC1->SQR1 = 0U; // Одно измерение в последовательности.
    ADC1->SQR3 = 1U; // Канал 1 соответствует PA1.
    ADC1->SMPR2 |= ADC_SMPR2_SMP1; // 480 периодов на выборку.
    ADC1->CR2 = ADC_CR2_ADON;
}

void Potentiometer_Update(void)
{
    if ((ADC1->SR & ADC_SR_EOC) != 0U)
    {
        potAdcRaw = (uint16_t)(ADC1->DR & POT_ADC_MAX);
    }

    // Запускаем следующее измерение и прочитаем его при очередном опросе.
    ADC1->CR2 |= ADC_CR2_SWSTART;
}
