#ifndef BENCH_CAN_DRIVER_H
#define BENCH_CAN_DRIVER_H

#include <stdint.h>
typedef enum
{
    CAN_TX_IDLE,              // Нет активного запроса или нового результата.
    CAN_TX_PENDING,           // Контроллер ещё обрабатывает запрос.
    CAN_TX_OK,                // Кадр успешно передан.
    CAN_TX_ARBITRATION_LOST,  // Запрос завершился проигрышем арбитража.
    CAN_TX_ERROR,             // Запрос завершился ошибкой передачи.
    CAN_TX_ABORTED            // Запрос отменён.
} CanTxResult;

typedef struct
{
    uint32_t id;       // Идентификатор кадра.
    uint8_t  ide;      // 0 — стандартный ID, 1 — расширенный.
    uint8_t  rtr;      // 0 — кадр данных, 1 — удалённый запрос.
    uint8_t  dlc;      // Код длины из заголовка.
    uint8_t  data[8];  // Массив байтов данных.
} CanFrame;

typedef enum
{
    CAN_TX_INVALID,  // Некорректный кадр.
    CAN_TX_BUSY,     // Буфер занят или результат ещё не прочитан.
    CAN_TX_QUEUED    // Запрос на отправку выставлен.
} CanTxSubmit;


void CanClock(void);
void GpioClock(void);
void GpioCanConfig(void);
int CAN1_EnterInit(void);
int CAN1_LeaveInit(void);
void CanBitTimeConfig(void);
void CanFilterConfig(void);
void AutoRetransmittionOff(void);
// NULL освобождает первый кадр FIFO0 без копирования данных.
int CAN1_ReceiveMessage(CanFrame *frame);
CanTxResult CAN1_TransmissionResult(void);
CanTxSubmit CAN1_TransmitMessage(const CanFrame *frame);

#endif
