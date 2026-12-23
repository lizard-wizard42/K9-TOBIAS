#pragma once
// Independent firmware versions; bump when changing the corresponding board.
#define K9_LEGS_FIRMWARE_VERSION "1.8.0"   // Wi-Fi recovery without restart, OTA trial/rollback, smooth centring
#define K9_CAM_FIRMWARE_VERSION "1.0.15"
#ifdef K9_CAM_ONLY
#define K9_FIRMWARE_VERSION K9_CAM_FIRMWARE_VERSION
#else
#define K9_FIRMWARE_VERSION K9_LEGS_FIRMWARE_VERSION
#endif
