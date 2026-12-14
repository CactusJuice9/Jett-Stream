#pragma once
// Compile-time defaults. Everything here can be changed at runtime with !set / the web page
// and is then stored in flash (see settings.cpp).

#define JETT_VERSION "1.0.0"

// ---------------------------------------------------------------- motors
// Jett-Stream wiring: MX1616H dual H-bridge, IN2 -> GPIO18 (motor 1), IN4 -> GPIO19 (motor 2).
#define DEF_M1_PIN     18
#define DEF_M2_PIN     19
// Output range in % of full power. Any level above 0 maps into min..max, so the dead zone
// where the motor doesn't spin is skipped; level 0 is always fully off.
#define DEF_M_MIN      47      // ~120/255: lowest power at which the Jett motors reliably spin
#define DEF_M_MAX      100
#define DEF_PWM_FREQ   8000    // Hz (TCodeESP32 uses 8 kHz for vibes)
#define DEF_KICK_MS    0       // full power for this long when starting from 0 (0 = off)

// ---------------------------------------------------------------- Lovense emulation
#define DEF_LV_NAME    "Jett-Stream"
// Which Lovense toy to emulate (setting "toy"):
//   0 = Edge   (type P, 2 motors: Vibrate1 / Vibrate2 drive motor 1 / motor 2)
//   1 = Diamo  (type R, 1 motor:  Vibrate drives both motors, each with its own scale / offset)
// Type codes from buttplug.io's Lovense device list. Each toy advertises from its own Bluetooth
// address, so the app never reconnects a saved Edge to the bridge while it is a Diamo (and back).
#define DEF_TOY        0
// Firmware number in DeviceType. High value = the app never offers a "firmware update".
#define DEF_LV_FW      "999"
// Toy ID reported in DeviceType. The Lovense app checks it with Lovense's servers and rejects
// made-up IDs ("Unknown Toy"). Default: the public example ID from the lovesense-py protocol
// docs (github.com/qdot/lovesense-py, docs/protocol.rst). If it is ever rejected, set the ID
// of a Lovense toy you own.
#define DEF_LV_ID      "0082059AD3BD"
#define DEF_LV_SVC     "50300001-0023-4bd4-bbd5-a6920e4c5653"

// ---------------------------------------------------------------- network / TCode
#define DEF_HOSTNAME   "tcode"         // http://tcode.local, same as TCodeESP32
#define DEF_UDP_PORT   8000            // same as TCodeESP32 (MultiFunPlayer: UDP output)
#define DEF_AP_PASS    "jettsetup"     // setup hotspot password (min 8 chars)

// ---------------------------------------------------------------- system
#define DEF_DEBUG      1               // 0 quiet, 1 normal, 2 every command
#ifdef LED_BUILTIN
#define DEF_LED_PIN LED_BUILTIN
#else
#define DEF_LED_PIN -1
#endif
