#include "nccDebugPrint.hpp"

#if defined(NCC_HOST_BUILD)
#include <iostream>
void NccDebugPrint(const std::string& line)
{
    std::cout << line;
}
#else
#include "stm32l4xx_hal.h"
void NccDebugPrint(const std::string& line)
{
    for (char c : line)
    {
        ITM_SendChar(static_cast<uint32_t>(c));
    }
}
#endif
