#include "mui.h"

static void PutUint32Le(uint8_t *data, uint32_t value)
{
    for (uint32_t i = 0U; i < 4U; ++i)
    {
        data[i] = (uint8_t)(value >> (8U * i));
    }
}

static CanFrame BuildFeedbackFrame(uint32_t id, int16_t actualSpeed)
{
    CanFrame response = { .id = id, .dlc = 5U };
    const uint16_t speedBits = (uint16_t)actualSpeed;
    response.data[0] = (uint8_t)(speedBits & 0xFFU);
    response.data[1] = (uint8_t)(speedBits >> 8);
    // байты момента и Count/CRC оставляем нулевыми для стенда с МУИ
    return response;
}

static void FillBenchRecorderFrame(CanFrame *frame, uint32_t nowMs)
{
    if (frame->id == 0x302U)
    {
        // Тестовая дата регистратора: 05.12.2026, поля Day / Month / Year.
        const uint32_t date = 5U | (12U << 5) | (26U << 9);
        PutUint32Le(&frame->data[1], date);
    }
    else
    {
        // С 12:00:00 при каждом запуске. Время идёт от SysTick.
        const uint32_t secondsOfDay = (12U * 3600U + nowMs / 1000U) % 86400U;
        const uint32_t hours = secondsOfDay / 3600U;
        const uint32_t minutes = (secondsOfDay / 60U) % 60U;
        const uint32_t seconds = secondsOfDay % 60U;
        const uint32_t time = (hours << 16) | (minutes << 10) | (seconds << 4);
        PutUint32Le(&frame->data[0], time);
    }
}

void ServiceTx(BenchMessage *messages, uint32_t messageCount,
               uint32_t nowMs, int16_t speedRpm, int8_t direction)
{
    static uint32_t nextIndex;

    // драйвер очищает RQCP0 после завершения передачи, чтобы освободить буфер для нового запроса
    if (CAN1_TransmissionResult() == CAN_TX_PENDING)
    {
        return;
    }

    // обходим таблицу по кругу, чтобы частые кадры не вытесняли редкие
    for (uint32_t offset = 0U; offset < messageCount; ++offset)
    {
        const uint32_t index = (nextIndex + offset) % messageCount;
        BenchMessage *message = &messages[index];

        if ((uint32_t)(nowMs - message->lastQueuedMs) < message->periodMs) // если нет кадра на отправку по времени
        {
            continue;
        }

        // оба стендовых ПЧ сообщают одну скорость, какой бы канал ни вывело МУИ
        CanFrame frame = message->frame; // обращаемся к полю структуры по указаилю
        if (frame.id == 0x102U || frame.id == 0x202U)
        {
            frame = BuildFeedbackFrame(frame.id, speedRpm);
        }
        else if (frame.id == 0x104U || frame.id == 0x204U)
        {
            // в нейтрали сбрасываем бит Pwm в статусах обоих ПЧ
            const int pwmActive = direction != 0;
            frame.data[0] = pwmActive ? 0x02U : 0U; // Бит Pwm.
            frame.data[1] = pwmActive ? 0x05U : 0x03U; // Работа / готовность.
        }
        else if (frame.id == 0x302U || frame.id == 0x304U)
        {
            FillBenchRecorderFrame(&frame, nowMs);
        }

        if (CAN1_TransmitMessage(&frame) == CAN_TX_QUEUED) // запрос на отправку выставлен
        {
            message->lastQueuedMs = nowMs;
            nextIndex = (index + 1U) % messageCount;
        }

        // за проход ставим в единственный аппаратный буфер максимум один кадр
        return;
    }
}

