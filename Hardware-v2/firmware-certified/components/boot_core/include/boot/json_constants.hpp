// uses-cert: stamp-file GOLD C049-0D82-1738-2C99
/// @file
/// Syntax tokens, member names and value names of the JSON the device sends.
#pragma once

namespace boot {

/// Quote that opens and closes every JSON string.
constexpr char kJsonQuote[] = "\"";

/// Token that opens a JSON object.
constexpr char kJsonObjectOpen[] = "{";

/// Token that closes a JSON object.
constexpr char kJsonObjectClose[] = "}";

/// Token between two members of an object.
constexpr char kJsonFieldSeparator[] = ",";

/// Token between a member name and its value.
constexpr char kJsonNameSeparator[] = ":";

/// JSON literal of a true flag.
constexpr char kJsonTrue[] = "true";

/// JSON literal of a false flag.
constexpr char kJsonFalse[] = "false";

/// Member with the firmware name and version.
constexpr char kJsonFirmwareField[] = "firmware";

/// Member with the index of the running slot.
constexpr char kJsonSlotField[] = "slot";

/// Member with the content of the running slot.
constexpr char kJsonSlotContentField[] = "slot_content";

/// Member with the milliseconds since boot.
constexpr char kJsonUptimeField[] = "uptime_ms";

/// Member with the Wi-Fi state.
constexpr char kJsonWifiField[] = "wifi";

/// Member with the HTTP state.
constexpr char kJsonHttpField[] = "http";

/// Member that tells whether the running image is confirmed.
constexpr char kJsonConfirmedField[] = "confirmed";

/// Member with the outcome of the last write of the boot history.
constexpr char kJsonHistoryWriteField[] = "history_write";

/// Member that tells whether a safe image is present.
constexpr char kJsonSafeSlotField[] = "safe_slot_available";

/// Member with the cause of the last reset.
constexpr char kJsonResetReasonField[] = "reset_reason";

/// Member with the abnormal resets in a row.
constexpr char kJsonAbnormalCountField[] = "abnormal_count";

/// Slot content value of a production image.
constexpr char kJsonContentProduction[] = "production";

/// Slot content value of the safe image.
constexpr char kJsonContentSafe[] = "safe";

/// Slot content value of a slot with no image.
constexpr char kJsonContentEmpty[] = "empty";

/// History write value when the last write succeeded.
constexpr char kJsonHistoryOk[] = "ok";

/// History write value when the last write failed.
constexpr char kJsonHistoryFailed[] = "failed";

/// Reset reason value of a power-on reset.
constexpr char kJsonResetPowerOn[] = "power_on";

/// Reset reason value of a software reset.
constexpr char kJsonResetSoftware[] = "software";

/// Reset reason value of the RESET button.
constexpr char kJsonResetExternal[] = "external";

/// Reset reason value of a wake-up from deep sleep.
constexpr char kJsonResetDeepSleep[] = "deep_sleep";

/// Reset reason value of a panic.
constexpr char kJsonResetPanic[] = "panic";

/// Reset reason value of a watchdog.
constexpr char kJsonResetWatchdog[] = "watchdog";

/// Reset reason value of a brownout.
constexpr char kJsonResetBrownout[] = "brownout";

/// Reset reason value of a cause the firmware does not know.
constexpr char kJsonResetOther[] = "other";

}  // namespace boot
