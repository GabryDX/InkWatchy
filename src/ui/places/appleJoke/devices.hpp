// ============================================================================
// Broadcast Device Definitions — Apple Continuity BLE + Google Fast Pair (Optimized)
// ============================================================================
// This file defines all supported BLE advertising protocol device structs and packet generator declarations.
// Supported protocols: Apple Continuity, Google Fast Pair, Samsung Easy Setup,
//                      Lovespouse, Microsoft Swift Pair
#pragma once
#include <Arduino.h>
#include <cstdint>
#include <type_traits>

// ==================== Packet Type Enum ====================
// Defines all supported BLE advertising packet types, each corresponding to a different protocol and data format
enum PacketType : uint8_t {
  APPLE_AUDIO = 0,           // Apple Audio devices (AirPods/Beats, etc., 31 bytes)
  APPLE_SETUP = 1,           // Apple Setup devices (AppleTV/HomePod, etc., 23 bytes)
  ANDROID_FAST_PAIR = 2,     // Google Fast Pair (Android quick pairing, 12 bytes)
  APPLE_ACTION_MODAL = 3,    // Apple Continuity Action Modal (simulates NFC effect, 11 bytes)
  APPLE_IOS17_CRASH = 4,     // Apple Continuity iOS17 Crash (exploits system bug, 18 bytes)
  APPLE_AIRTAG = 5,          // Apple Airtag (triggers Find My popup, 31 bytes)
  APPLE_NOT_YOUR_DEVICE = 6, // Apple Continuity Not Your Device (unknown device tracking alert, 31 bytes)
  SAMSUNG_EASY_SETUP_BUDS = 7,  // Samsung Earbuds Easy Setup (Galaxy Buds series, 30 bytes)
  SAMSUNG_EASY_SETUP_WATCH = 8, // Samsung Watch Easy Setup (Galaxy Watch series, 15 bytes)
  FAST_PAIR_DEBUG = 9,       // Google Fast Pair Debug (test devices, 12 bytes)
  FAST_PAIR_NON_PRODUCTION = 10, // Google Fast Pair Non-Production (dev/test, 12 bytes)
  FAST_PAIR_PHONE_SETUP = 11,    // Google Fast Pair Phone Setup (phone-to-phone transfer, 12 bytes)
  LOVESPOUSE_PLAY = 12,      // Lovespouse Play (Bluetooth speaker control, 25 bytes)
  LOVESPOUSE_STOP = 13,      // Lovespouse Stop (stop playback, 25 bytes)
  MICROSOFT_SWIFT_PAIR = 14  // Microsoft Swift Pair (Windows quick pairing, variable length)
};

// ==================== Packet Length Constants ====================
// Fixed lengths (in bytes) of advertising packets per protocol, used for buffer pre-allocation and validation
constexpr size_t APPLE_AUDIO_PACKET_LEN = 31;         // Apple Audio packet length
constexpr size_t APPLE_SETUP_PACKET_LEN = 23;         // Apple Setup packet length
constexpr size_t FAST_PAIR_PACKET_LEN   = 7;          // Google Fast Pair packet length (Service Data format)
constexpr size_t APPLE_ACTION_MODAL_LEN = 11;         // Action Modal packet length
constexpr size_t APPLE_IOS17_CRASH_LEN  = 18;         // iOS17 Crash packet length
constexpr size_t APPLE_AIRTAG_PACKET_LEN = 31;        // Airtag packet length
constexpr size_t APPLE_NOT_YOUR_DEVICE_LEN = 31;      // Not Your Device packet length
constexpr size_t SAMSUNG_BUDS_PACKET_LEN = 30;        // Samsung Buds packet length
constexpr size_t SAMSUNG_WATCH_PACKET_LEN = 15;       // Samsung Watch packet length
constexpr size_t LOVESPOUSE_PACKET_LEN = 25;          // Lovespouse packet length (including payload prefix FF FF)
constexpr size_t SWIFT_PAIR_PACKET_LEN = 26;          // Swift Pair maximum packet length (1 len + 2 company + 3 hdr + 20 name)

// ==================== Apple BLE Device Struct ====================
// Device definition for Apple Audio and Apple Setup protocols
// Uses __attribute__((packed)) to ensure compact storage and save Flash space
struct __attribute__((packed, aligned(4))) AppleDevice {
  const char* name;     // Device name (for log output only, stored in Flash)
  uint8_t modelId;      // Device model ID (determines the device icon shown in the popup)
  PacketType type;      // Packet type (APPLE_AUDIO or APPLE_SETUP)
  uint8_t bodySeed;     // Body data seed (generates unique identifier to prevent device conflicts)
};

// ==================== Google Fast Pair Device Struct ====================
// Google Fast Pair protocol uses a 3-byte modelId to identify devices
struct __attribute__((packed, aligned(4))) FastPairDevice {
  const char* name;       // Device name (for log output only)
  const uint8_t modelId[3]; // 3-byte model ID (big-endian, obtained from Google's official database)
};

// ==================== Custom Broadcast Device ====================
// Reuses AppleDevice struct to allow users to easily add custom devices
typedef AppleDevice CustomDevice;

// ==================== Apple Continuity Action Modal Device Struct ====================
// Action Modal protocol uses actionId to determine popup content (e.g., payment, sharing, etc.)
struct __attribute__((packed, aligned(4))) AppleActionModalDevice {
  const char* name;     // Device name (for log output only)
  const uint8_t actionId[2]; // Action ID (determines popup type and content)
};

// ==================== Apple Continuity iOS17 Crash Device Struct ====================
// iOS17 Crash protocol, exploits an Apple system bug causing device crash
struct __attribute__((packed, aligned(4))) AppleIos17CrashDevice {
  const char* name;     // Device name (for log output only)
  const uint8_t actionId[2]; // Action ID (specific action that triggers the crash)
};

// ==================== Apple Airtag Device Struct ====================
// Airtag protocol, triggers the iPhone "Find My" popup
struct __attribute__((packed, aligned(4))) AppleAirtagDevice {
  const char* name;     // Device name (for log output only)
  const uint8_t modelId[4]; // 4-byte model ID (contains Airtag model info)
};

// ==================== Apple Not Your Device Struct ====================
// Not Your Device protocol, triggers the iPhone "Not Your Device" popup
struct __attribute__((packed, aligned(4))) AppleNotYourDevice {
  const char* name;     // Device name (for log output only)
  const uint8_t modelId[4]; // 4-byte model ID (contains color and model info)
};

// ==================== Samsung Easy Setup Buds Device Struct ====================
// Samsung Earbuds Easy Setup protocol
struct __attribute__((packed, aligned(4))) SamsungBudsDevice {
  const char* name;       // Device name (for log output only)
  const uint8_t modelId[3]; // 3-byte model ID (unique identifier for Samsung devices)
};

// ==================== Samsung Easy Setup Watch Device Struct ====================
// Samsung Watch Easy Setup protocol
struct __attribute__((packed, aligned(4))) SamsungWatchDevice {
  const char* name;       // Device name (for log output only)
  const uint8_t modelId[2]; // 2-byte model ID
};

// ==================== Lovespouse Device Struct ====================
// Lovespouse protocol for Bluetooth speaker playback control
struct __attribute__((packed, aligned(4))) LovespouseDevice {
  const char* name;       // Device name (for log output only)
  const uint8_t commandId[6]; // 6-byte command ID (determines playback content)
};

// ==================== Microsoft Swift Pair Device Struct ====================
// Microsoft Swift Pair protocol for Windows quick pairing
struct __attribute__((packed, aligned(4))) SwiftPairDevice {
  const char* name;       // Device name (used directly in the advertising packet payload)
};

// ==================== Compile-Time Type Safety Checks ====================
// Verify at compile time that structs meet memory layout requirements to prevent runtime errors
static_assert(std::is_trivial<AppleDevice>::value,       "AppleDevice must be trivial");
static_assert(std::is_standard_layout<AppleDevice>::value, "AppleDevice must be standard layout");
static_assert(std::is_trivial<FastPairDevice>::value,    "FastPairDevice must be trivial");
static_assert(std::is_standard_layout<FastPairDevice>::value, "FastPairDevice must be standard layout");
static_assert(sizeof(AppleDevice) == sizeof(CustomDevice), "CustomDevice must match AppleDevice");

// ==================== External Array Declarations ====================
// Device list array declarations; actual definitions are in devices.cpp
// Apple devices
extern const AppleDevice    ALL_DEVICES[];                  // Master Apple device list (Audio + Setup)
extern const int            NUM_APPLE_DEVICES;              // Number of Apple devices
extern const FastPairDevice FAST_PAIR_DEVICES[];            // Google Fast Pair device list
extern const int            NUM_FASTPAIR_DEVICES;           // Number of Fast Pair devices
// extern const CustomDevice   CUSTOM_DEVICES[];               // Custom device list (migrated to ALL_DEVICES)
// extern const int            NUM_CUSTOM_DEVICES;             // Number of custom devices (migrated)

// Apple Continuity extended devices
extern const AppleActionModalDevice APPLE_ACTION_MODAL_DEVICES[];  // Action Modal device list
extern const int                   NUM_APPLE_ACTION_MODAL_DEVICES; // Number of Action Modal devices
extern const AppleIos17CrashDevice APPLE_IOS17_CRASH_DEVICES[];    // iOS17 Crash device list
extern const int                   NUM_APPLE_IOS17_CRASH_DEVICES;   // Number of iOS17 Crash devices
extern const AppleAirtagDevice     APPLE_AIRTAG_DEVICES[];          // Airtag device list
extern const int                   NUM_APPLE_AIRTAG_DEVICES;        // Number of Airtag devices
extern const AppleNotYourDevice    APPLE_NOT_YOUR_DEVICE_DEVICES[]; // Not Your Device list
extern const int                   NUM_APPLE_NOT_YOUR_DEVICE_DEVICES; // Number of Not Your Device entries

// Samsung devices
extern const SamsungBudsDevice     SAMSUNG_BUDS_DEVICES[];          // Samsung Earbuds device list
extern const int                   NUM_SAMSUNG_BUDS_DEVICES;        // Number of Samsung Earbuds devices
extern const SamsungWatchDevice    SAMSUNG_WATCH_DEVICES[];         // Samsung Watch device list
extern const int                   NUM_SAMSUNG_WATCH_DEVICES;       // Number of Samsung Watch devices

// Google Fast Pair extended devices
extern const FastPairDevice        FAST_PAIR_DEBUG_DEVICES[];       // Fast Pair Debug device list
extern const int                   NUM_FAST_PAIR_DEBUG_DEVICES;     // Number of Fast Pair Debug devices
extern const FastPairDevice        FAST_PAIR_NON_PRODUCTION_DEVICES[]; // Fast Pair Non-Production device list
extern const int                   NUM_FAST_PAIR_NON_PRODUCTION_DEVICES; // Number of Fast Pair Non-Production devices
extern const FastPairDevice        FAST_PAIR_PHONE_SETUP_DEVICES[];    // Fast Pair Phone Setup device list
extern const int                   NUM_FAST_PAIR_PHONE_SETUP_DEVICES;   // Number of Fast Pair Phone Setup devices

// Lovespouse devices
extern const LovespouseDevice      LOVESPOUSE_PLAY_DEVICES[];       // Lovespouse Play device list
extern const int                   NUM_LOVESPOUSE_PLAY_DEVICES;     // Number of Lovespouse Play devices
extern const LovespouseDevice      LOVESPOUSE_STOP_DEVICES[];       // Lovespouse Stop device list
extern const int                   NUM_LOVESPOUSE_STOP_DEVICES;     // Number of Lovespouse Stop devices

// Microsoft Swift Pair devices
extern const SwiftPairDevice       SWIFT_PAIR_DEVICES[];            // Swift Pair device list
extern const int                   NUM_SWIFT_PAIR_DEVICES;          // Number of Swift Pair devices

// ==================== Packet Generator Function Declarations ====================
// Generates BLE advertising packet data based on device info
// Parameters:
//   device - Reference to device info struct
//   buffer - Output buffer (caller is responsible for allocating sufficient space)
//   outLength - Output generated packet length

// Apple device packet generation
void generatePacket(const AppleDevice& device, uint8_t* buffer, size_t& outLength);
// Google Fast Pair packet generation
void generateFastPairPacket(const FastPairDevice& device, uint8_t* buffer, size_t& outLength);
// Custom device packet generation (reuses AppleDevice logic)
void generateCustomPacket(const CustomDevice& device, uint8_t* buffer, size_t& outLength);

// Apple Continuity extended packet generation
void generateAppleActionModalPacket(const AppleActionModalDevice& device, uint8_t* buffer, size_t& outLength);
void generateAppleIos17CrashPacket(const AppleIos17CrashDevice& device, uint8_t* buffer, size_t& outLength);
void generateAppleAirtagPacket(const AppleAirtagDevice& device, uint8_t* buffer, size_t& outLength);
void generateAppleNotYourDevicePacket(const AppleNotYourDevice& device, uint8_t* buffer, size_t& outLength);

// Samsung device packet generation
void generateSamsungBudsPacket(const SamsungBudsDevice& device, uint8_t* buffer, size_t& outLength);
void generateSamsungWatchPacket(const SamsungWatchDevice& device, uint8_t* buffer, size_t& outLength);

// Lovespouse and Swift Pair packet generation
void generateLovespousePacket(const LovespouseDevice& device, uint8_t* buffer, size_t& outLength);
void generateSwiftPairPacket(const SwiftPairDevice& device, uint8_t* buffer, size_t& outLength);