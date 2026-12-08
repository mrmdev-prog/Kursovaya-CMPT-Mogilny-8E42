#include <stddef.h>
#include <stdint.h>
#include "stm32f4xx.h"
#include "button.h"
#include "can_driver.h"
#include "clock.h"
#include "encoder.h"
#include "motor.h"
#include "mui.h"
#include "potentiometer.h"

int main(void)
{
const int clockStatus = SysClock();
if (clockStatus != 0)
{
    return clockStatus;
}
md13s_init();

CanClock();
GpioClock();
GpioCanConfig();
if (CAN1_EnterInit() != 0)
{
    return 3;
}
CanBitTimeConfig();
CanFilterConfig();
AutoRetransmittionOff();
if (CAN1_LeaveInit() != 0)
{
    return 4;
}

if (SysTick_Config(SystemCoreClock / 1000U) != 0U)
{
    return 5;
}

Potentiometer_Init();
UserButton_Init();
Encoder_Init(benchTimeMs);


// В 0x0A2 положение нейтрали кодируется числом 1000, а не нулём.
BenchMessage messages[] = {
    { .frame = { .id = 0x102U, .dlc = 5U }, .periodMs = 5U },
    { .frame = { .id = 0x202U, .dlc = 5U }, .periodMs = 5U },
    { .frame = { .id = 0x104U, .dlc = 8U , .data = {[4] = 100U} }, .periodMs = 100U },
    { .frame = { .id = 0x204U, .dlc = 8U, .data = {[4] = 100U} }, .periodMs = 100U },
    { .frame = { .id = 0x106U, .dlc = 8U,
                 .data = {0xC8U, 0x00U, 0xFAU, 0x00U, 0U, 0U, 0x4DU, 0U} }, .periodMs = 1000U },

    { .frame = { .id = 0x206U, .dlc = 8U,
                 .data = {0xDCU, 0x00U, 0x18U, 0x01U, 0U, 0U, 0x4FU, 0U} }, .periodMs = 1000U },
    { .frame = { .id = 0x302U, .dlc = 8U }, .periodMs = 1000U },
    { .frame = { .id = 0x304U, .dlc = 8U }, .periodMs = 1000U },
    { .frame = { .id = 0x0A2U, .dlc = 8U, .data = {0xE8U, 0x03U} }, .periodMs = 100U }
};
const uint32_t messageCount = sizeof messages / sizeof messages[0];
uint32_t lastPotSampleMs = benchTimeMs;
int16_t actualSpeedRpm = 0;

while(1)
{
    // Освобождаем FIFO: управление стендом не использует принятые данные.
    CAN1_ReceiveMessage(NULL);
    const uint32_t nowMs = benchTimeMs;
    if (nowMs != lastPotSampleMs)
    {
        lastPotSampleMs = nowMs;
        UserButton_Update(nowMs);
        Potentiometer_Update();
        const uint32_t motorDutyPercent = (uint32_t)potAdcRaw * 100U / POT_ADC_MAX;
        md13s_update(motorDutyPercent, benchDirection);

        const int16_t measuredRpm = (int16_t)Encoder_Update(nowMs);
        actualSpeedRpm = measuredRpm * md13s_direction_sign();
    }

    ServiceTx(messages, messageCount, nowMs, actualSpeedRpm, benchDirection);
}
}
