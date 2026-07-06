#include "uartTransport.hpp"
#include "usart.h"
#include "cmsis_os2.h"
#include <cstring>

// Framing: [4-byte length, native/little-endian][payload bytes], identical to what
// mininet-v2's NccPhy::Receive/Unicast already send over a TCP socket (see
// nccPhy.cpp:161-222) — no ntohl/htonl conversion there either, so this is a
// byte-for-byte match as long as both ends are little-endian (true for both the
// Cortex-M4 here and the PC's x86/ARM UT.cpp process).
//
// RX path: HAL_UART_Receive_IT re-arms itself one byte at a time from
// HAL_UART_RxCpltCallback (ISR context) into a FreeRTOS byte queue; UartRxTask
// reassembles frames from that queue and invokes the caller's callback.
// TX path: UartTransport_Send blocks the calling task on a mutex, then does a
// blocking HAL_UART_Transmit — frames here are small (one LogonResponse/TBTP for a
// single UT), so this is a few milliseconds at typical UART baud rates and never
// contends with the RX interrupt.

static void (*s_onFrameReceived)(std::vector<uint8_t>&& frame) = nullptr;
static osMessageQueueId_t s_rxByteQueue = nullptr;
static osMutexId_t s_txMutex = nullptr;
static uint8_t s_rxByte = 0;

extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart)
{
    if (huart->Instance != USART2) return;

    uint8_t b = s_rxByte;
    osMessageQueuePut(s_rxByteQueue, &b, 0, 0);
    HAL_UART_Receive_IT(&huart2, &s_rxByte, 1);
}

static bool ReadExactBytes(uint8_t* dst, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        uint8_t b;
        if (osMessageQueueGet(s_rxByteQueue, &b, nullptr, osWaitForever) != osOK)
            return false;
        dst[i] = b;
    }
    return true;
}

static void UartRxTaskEntry(void* /*arg*/)
{
    const uint32_t kMaxFrameBytes = 16 * 1024; // guard against a desynced/corrupted stream

    for (;;)
    {
        uint32_t len = 0;
        if (!ReadExactBytes(reinterpret_cast<uint8_t*>(&len), sizeof(len)))
            continue;

        if (len == 0 || len > kMaxFrameBytes)
            continue; // desynced — drop and keep resyncing byte-by-byte on the next length field

        std::vector<uint8_t> payload(len);
        if (!ReadExactBytes(payload.data(), len))
            continue;

        if (s_onFrameReceived)
            s_onFrameReceived(std::move(payload));
    }
}

void UartTransport_Init(void (*onFrameReceived)(std::vector<uint8_t>&& frame))
{
    s_onFrameReceived = onFrameReceived;

    s_rxByteQueue = osMessageQueueNew(512, sizeof(uint8_t), nullptr);
    s_txMutex = osMutexNew(nullptr);

    osThreadAttr_t rxTaskAttr = {0};
    rxTaskAttr.name = "NccUartRx";
    rxTaskAttr.stack_size = 2048;
    rxTaskAttr.priority = osPriorityAboveNormal;
    osThreadNew(UartRxTaskEntry, nullptr, &rxTaskAttr);

    HAL_UART_Receive_IT(&huart2, &s_rxByte, 1);
}

void UartTransport_Send(const std::vector<uint8_t>& payload)
{
    uint32_t len = static_cast<uint32_t>(payload.size());

    std::vector<uint8_t> frame(sizeof(len) + payload.size());
    std::memcpy(frame.data(), &len, sizeof(len));
    if (!payload.empty())
        std::memcpy(frame.data() + sizeof(len), payload.data(), payload.size());

    osMutexAcquire(s_txMutex, osWaitForever);
    HAL_UART_Transmit(&huart2, frame.data(), static_cast<uint16_t>(frame.size()), HAL_MAX_DELAY);
    osMutexRelease(s_txMutex);
}
