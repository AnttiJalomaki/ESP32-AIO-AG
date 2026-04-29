#include "../config/defines.h"
#include "../utils/log.h"
#include "network/ethernet.h"
#include "autosteer/autosteer.h"
#include "WebServer_ESP32_SC_W6100.h"
#include "network/udp.h"
#include "../hardware/i2c_manager.h"
#include "hardware/hardware.h"
#include "tasks.h"
#include "w6100/esp32_sc_w6100.h"

#include <esp_system.h>

namespace {

void logStackWarning(const char* taskName) {
  TaskHandle_t task = xTaskGetHandle(taskName);
  if (!task) {
    return;
  }

  UBaseType_t freeWords = uxTaskGetStackHighWaterMark(task);
  uint32_t freeBytes = static_cast<uint32_t>(freeWords) * sizeof(StackType_t);
  if (freeBytes < DIAG_STACK_WARN_BYTES) {
    warningf("STACK_LOW task=%s free=%lu", taskName, static_cast<unsigned long>(freeBytes));
  }
}

void logDiagnosticsHeartbeat() {
  static uint32_t sequence = 0;
  UdpRuntimeStats udpStats = getUdpRuntimeStats();

  infof("HB seq=%lu ms=%lu reset=%d heap=%lu minHeap=%lu link=%d ip=%s gpsTx=%lu corrRx=%lu steerTx=%lu steerRx=%lu txFail=%lu",
        static_cast<unsigned long>(sequence++),
        static_cast<unsigned long>(millis()),
        static_cast<int>(esp_reset_reason()),
        static_cast<unsigned long>(ESP.getFreeHeap()),
        static_cast<unsigned long>(ESP.getMinFreeHeap()),
        ETH.linkUp() ? 1 : 0,
        ETH.localIP().toString().c_str(),
        static_cast<unsigned long>(udpStats.gpsTxPackets),
        static_cast<unsigned long>(udpStats.gpsCorrectionRxPackets),
        static_cast<unsigned long>(udpStats.autosteerTxPackets),
        static_cast<unsigned long>(udpStats.autosteerRxPackets),
        static_cast<unsigned long>(udpStats.txFailures));
}

} // namespace

void setup() {
  // Initialize basic logging first
  initLogging();

  // Log system startup
  info("System Startup - Version " + String(FIRMWARE_VERSION) + " (" + String(BUILD_DATE) + ")");
  LOGSerial.println("//////////////////////////");
  LOGSerial.println("/////  ESP32-AIO-AG  /////");
  LOGSerial.println("//////////////////////////");



  initializeEthernet();
  debug("Ethernet initialized");
  initUDPLogging();

  hw::init();
  debug("Hardware initialized");

  if (!create_tasks()) {
    error("Task creation failed");
  }
  debug("Tasks created");

  if (!initUDP()) {
    error("UDP initialization failed");
  }
  debug("UDP initialized");

  info("System ready");
}


void loop() {
  static uint32_t lastHeartbeat = 0;
  static uint32_t lastStackCheck = 0;
  uint32_t now = millis();

  if (now - lastHeartbeat >= DIAG_HEARTBEAT_INTERVAL_MS) {
    lastHeartbeat = now;
    logDiagnosticsHeartbeat();
  }

  if (now - lastStackCheck >= 10000) {
    lastStackCheck = now;
    logStackWarning("was_task");
    logStackWarning("imu_task");
    logStackWarning("buttons_task");
    logStackWarning("autoSteerTask");
    logStackWarning("gpsTask");
#if GPS_HEADING
    logStackWarning("headingTask");
#endif
  }

  delay(10);
}
