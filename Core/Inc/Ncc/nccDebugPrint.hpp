#pragma once
#include <string>

// Debug-text output, independent of the UART used for the NCC<->UT wire protocol
// (mixing human-readable log lines into that framed binary stream would corrupt it).
// Routed over ITM/SWO (ARM's standard debug trace channel over the ST-Link's SWD
// connection, no extra wiring needed) so it's visible in STM32CubeIDE's SWV Console
// with zero impact on the USART2 link. ITM_SendChar() is a safe no-op when no
// debugger is attached/monitoring, so this never blocks.
void NccDebugPrint(const std::string& line);
