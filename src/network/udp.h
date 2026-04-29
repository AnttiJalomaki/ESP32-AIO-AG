#ifndef UDP_H
#define UDP_H

#include <stdint.h>

struct UdpRuntimeStats {
    uint32_t autosteerRxPackets;
    uint32_t autosteerTxPackets;
    uint32_t gpsCorrectionRxPackets;
    uint32_t gpsTxPackets;
    uint32_t txFailures;
};

// Function to initialize all UDP services
bool initUDP();
UdpRuntimeStats getUdpRuntimeStats();

#endif //UDP_H
