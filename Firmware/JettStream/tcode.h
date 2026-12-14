#pragma once
// TCode (v0.3/v0.4 subset) for vibration channels: V0 -> motor 1, V1 -> motor 2.
//   V0 / V1 <digits>        level as a decimal fraction: V05 = 50 %, V07500 = 75 %, V0 0 = off
//   ...I<ms>                reach the level over <ms> milliseconds
//   ...S<speed>             reach the level at <speed> (1/10000 of full range per 100 ms)
//   D0 / D1 / D2 / DSTOP    device info / TCode version / channel list / stop everything
// Other channels (L0, R0, A0, ...) are accepted and ignored, so multi-axis scripts work.
#include <Arduino.h>

namespace TCode {
typedef void (*ReplyFn)(const String& text);
// Process one line (may hold several space-separated commands). reply may be null.
void line(const String& text, ReplyFn reply);
uint32_t commandCount();
}
