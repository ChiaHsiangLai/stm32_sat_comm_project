#pragma once
#include <cstdint>
#include <vector>

// Framed transport over USART2 (ST-Link VCP): [4-byte little-endian length][payload],
// mirroring the exact wire format mininet-v2's NccPhy::Receive/Unicast already used
// over TCP sockets (see nccPhy.cpp) so the PC-side UT.cpp needs no protocol changes,
// only its transport swapped from a socket fd to a serial fd.
//
// UartTransport_Init() starts the RX task that reassembles frames and hands each
// complete payload to onFrameReceived (called from that task's context — keep it
// fast, it runs NccMac::Receive()).
// UartTransport_Send() blocks the calling task until the frame is queued for
// transmission; safe to call from multiple tasks (mutex-protected).

void UartTransport_Init(void (*onFrameReceived)(std::vector<uint8_t>&& frame));
void UartTransport_Send(const std::vector<uint8_t>& payload);
