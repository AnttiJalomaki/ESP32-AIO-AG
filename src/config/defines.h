#ifndef DEFINES_H
#define DEFINES_H

#define FIRMWARE_VERSION "0.0.2-valtra-n143-single-gps"
#define BUILD_DATE __DATE__ " " __TIME__

#define LOGSerial USBSerial

#define GPSSerial Serial2
#define GPSSerial2 Serial1

// Current Valtra N143 setup uses one GPS antenna. Override with
// -DGPS_HEADING=1 only when the heading receiver is installed and wired.
#ifndef GPS_HEADING
#define GPS_HEADING 0
#endif

#define STATIC_IP_ADDR {192, 168, 178, 126}
#define STATIC_GW_ADDR {192, 168, 178, 1}
#define STATIC_SN_ADDR {255, 255, 255, 0}
#define STATIC_DNS_ADDR {8, 8, 8, 8}

#define USE_DHCP false

#define GPS_DEFAULT_CONFIGURATION false

#define BUTTONS_TASK_PRIORITY 6
#define WAS_TASK_PRIORITY 4
#define AUTOSTEER_TASK_PRIORITY 5
#define IMU_TASK_PRIORITY 3
#define GPS_TASK_PRIORITY (10)
#define HEADING_TASK_PRIORITY (10)

#define DIAG_HEARTBEAT_INTERVAL_MS 1000
#define DIAG_STACK_WARN_BYTES 512

#define AgOpenGPS_UDP_PORT 9999
#define STEER_UDP_PORT 8888
#define GPS_UDP_PORT 2233

#endif // DEFINES_H
