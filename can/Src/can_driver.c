#include <stddef.h>
#include <stdint.h>
#include "stm32f4xx.h"
#include "can_driver.h"

void CanClock(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_CAN1EN; //тактирование CAN1
}
void GpioClock(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN; //тактирование порта gpio d
}
void GpioCanConfig(void)
{
    GPIOD->MODER = (GPIOD->MODER & ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE1)) | GPIO_MODER_MODE0_1 | GPIO_MODER_MODE1_1; //очистка значения и включение альтернативной функции пина

    GPIOD->OTYPER &=  ~(GPIO_OTYPER_OT0 | GPIO_OTYPER_OT1); //тип push pull

    GPIOD->AFR[0] = (GPIOD->AFR[0] & ~0xFFU) | 0x99U; //задание самой альтернативной функции
}

int CAN1_EnterInit(void)
{
    /* Одновременно снимаем запрос сна и запрашиваем инициализацию. */
    CAN1->MCR = (CAN1->MCR & ~CAN_MCR_SLEEP) | CAN_MCR_INRQ;

    const uint32_t stateMask = CAN_MSR_SLAK | CAN_MSR_INAK;

    for (uint32_t attempt = 0U; attempt < 0x1000U; ++attempt)
    {
        if ((CAN1->MSR & stateMask) == CAN_MSR_INAK)
        {
            return 0;  // Режим инициализации подтверждён.
        }
    }

    return 1;  // Подтверждение не получено за отведённое число проверок.
}

int CAN1_LeaveInit(void)
{
    /* Снимаем запрос инициализации и ждём, пока INAK станет нулём. */
    CAN1->MCR &= ~CAN_MCR_INRQ;

    const uint32_t stateMask = CAN_MSR_INAK;

    for (uint32_t attempt1 = 0U; attempt1 < 0x1000U; ++attempt1)
    {
        if ((CAN1->MSR & stateMask) == 0U)
        {
            return 0;  // Выход из инициализации подтверждён.
        }
    }

    return 1;  // Подтверждение не получено за отведённое число проверок.
}

void CanBitTimeConfig(void)
{
    //настройка времени бита
    CAN1->BTR &= ~(CAN_BTR_SJW_0 | CAN_BTR_SJW_1);

    CAN1->BTR = (CAN1->BTR & ~(CAN_BTR_TS1_0 | CAN_BTR_TS1_1 | CAN_BTR_TS1_2 | CAN_BTR_TS1_3)) | (CAN_BTR_TS1_2 | CAN_BTR_TS1_3);

    CAN1->BTR = (CAN1->BTR & ~(CAN_BTR_TS2_0 | CAN_BTR_TS2_1 | CAN_BTR_TS2_2)) | CAN_BTR_TS2_0;

    CAN1->BTR = (CAN1->BTR & ~CAN_BTR_BRP) | 1U;
}
void CanFilterConfig(void){
    //настройка фильтров
    CAN1->FMR |= CAN_FMR_FINIT; //режим инициализации для фильтра

    CAN1->FA1R &= ~1U; //отключение нулевого банка для настройки

    CAN1->FM1R &= ~CAN_FM1R_FBM0; //настройка на режим маски

    CAN1->FS1R &= ~CAN_FS1R_FSC0; //настройка нарезки регистра (на 4 сегмента по 16 бит)

    CAN1->FFA1R &= ~CAN_FFA1R_FFA0; // настройка на буфер FIFO0 для временного хранения сообщений

    CAN1->sFilterRegister[0].FR1 = 0U; //любой корректно принятый кадр пропустить

    CAN1->sFilterRegister[0].FR2 = 0U;

    CAN1->FA1R |= 1U;          // включаем банк 0.
    CAN1->FMR &= ~CAN_FMR_FINIT; //выходим из режима инициализации
}

void AutoRetransmittionOff(void)
{
    CAN1->MCR |= CAN_MCR_NART;
}

int CAN1_ReceiveMessage(CanFrame *frame)
{
    if ((CAN1->RF0R & CAN_RF0R_FMP0) == 0U) // если нет кадров в очереди
    {
        return 0;
    }

    if (frame == NULL)
    {
        CAN1->RF0R = CAN_RF0R_RFOM0;
        return 1;
    }

    const uint32_t rir = CAN1->sFIFOMailBox[0].RIR; //ide
    const uint32_t rdtr = CAN1->sFIFOMailBox[0].RDTR; //dlc
    const uint32_t low = CAN1->sFIFOMailBox[0].RDLR; //данные
    const uint32_t high = CAN1->sFIFOMailBox[0].RDHR; //данные
    CAN1->RF0R = CAN_RF0R_RFOM0; //освобождаем место после прочтения кадра

    frame->ide = (uint8_t)((rir >> 2) & 1U); 
    frame->id = frame->ide ? ((rir >> 3) & 0x1FFFFFFFU)
                           : ((rir >> 21) & 0x7FFU); // стандартный 11 бит
    frame->dlc = (uint8_t)(rdtr & 0xFU);
    uint32_t length = frame->dlc;
    if (length > 8U) length = 8U;
    frame->rtr = (uint8_t)((rir >> 1) & 1U);
    if (frame->rtr != 0U) length = 0U;
    
    for (uint32_t i = 0U; i < 8U; ++i)
    {
        uint32_t word = i < 4U ? low : high;
        frame->data[i] = i < length
                         ? (uint8_t)(word >> (8U * (i % 4U))) : 0U;
    }
    return 1;
}


// берем из CAN Frame раскладываем по регистрам передающего буфера и ставим на отправку
CanTxSubmit CAN1_TransmitMessage(const CanFrame *frame)
{
    if (!frame || frame->dlc > 8U || frame->ide > 1U || frame->rtr > 1U)
    {
        return CAN_TX_INVALID;
    }

    const uint32_t maxId = frame->ide ? 0x1FFFFFFFU : 0x7FFU;
    if (frame->id > maxId)
    {
        return CAN_TX_INVALID;
    }

    const uint32_t tsr = CAN1->TSR;
    if ((tsr & CAN_TSR_TME0) == 0U || (tsr & CAN_TSR_RQCP0) != 0U) //ящик не пуст и нет флага на успешную отправку прошлого сообщения

    {
        return CAN_TX_BUSY;
    }

    uint32_t tir;
    if (frame->ide != 0U)
    {
        tir = (frame->id << 3) | CAN_TI0R_IDE; // нестандарт
    }
    else
    {
        tir = frame->id << 21; // стандарт
    }

    uint32_t words[2] = {0U, 0U};

    if (frame->rtr != 0U)
    {
        tir |= CAN_TI0R_RTR; // если удаленный запрос
    }
    else
    {
        for (uint32_t i = 0U; i < frame->dlc; ++i)
        {
            words[i / 4U] |= (uint32_t)frame->data[i] << (8U * (i % 4U)); //распеределяем данные по двум элементам массива для дальнейшего распределения по регистрам
        }
    }

    CAN1->sTxMailBox[0].TIR  = tir;
    CAN1->sTxMailBox[0].TDTR = frame->dlc;
    CAN1->sTxMailBox[0].TDLR = words[0];
    CAN1->sTxMailBox[0].TDHR = words[1];

    CAN1->sTxMailBox[0].TIR = tir | CAN_TI0R_TXRQ;
    return CAN_TX_QUEUED; // в очереди на отправку
}

// разбор результата передачи
CanTxResult CAN1_TransmissionResult(void)
{
    const uint32_t tsr = CAN1->TSR;

    if ((tsr & CAN_TSR_RQCP0) == 0U)
    {
        return (tsr & CAN_TSR_TME0) != 0U ? CAN_TX_IDLE : CAN_TX_PENDING; 
        //проверка есть ли передача сейчас
    }

    CAN1->TSR = CAN_TSR_RQCP0; //очищаем все биты состояние через этот бит
    
    if ((tsr & CAN_TSR_TXOK0) != 0U)
    {
        return CAN_TX_OK;
    }
    if ((tsr & CAN_TSR_ALST0) != 0U)
    {
        return CAN_TX_ARBITRATION_LOST;
    }
    if ((tsr & CAN_TSR_TERR0) != 0U)
    {
        return CAN_TX_ERROR;
    }

    return CAN_TX_ABORTED;
}


