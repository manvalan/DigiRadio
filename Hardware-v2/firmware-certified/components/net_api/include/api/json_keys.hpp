// uses-cert: stamp-file GOLD 4407-595A-C2BC-DA9D
/// @file
/// Member names and tokens of the app contract, taken from the legacy
/// firmware.
#pragma once

#include <string_view>

namespace api::keys {

constexpr std::string_view kStatus = "status";
constexpr std::string_view kReason = "reason";
/// Only member of the error body of the legacy firmware.
constexpr std::string_view kError = "error";

/// Members of the tuner status.
constexpr std::string_view kBooted = "booted";
constexpr std::string_view kBand = "band";
constexpr std::string_view kLocked = "locked";
constexpr std::string_view kVolume = "volume";
constexpr std::string_view kFm = "fm";
constexpr std::string_view kDab = "dab";
constexpr std::string_view kFrequencyKhz = "frequency_khz";
constexpr std::string_view kRssiDbuv = "rssi_dbuv";
constexpr std::string_view kSnrDb = "snr_db";
constexpr std::string_view kFreqoffPpm = "freqoff_ppm";
constexpr std::string_view kStereo = "stereo";
constexpr std::string_view kStationName = "station_name";
constexpr std::string_view kRadiotext = "radiotext";
constexpr std::string_view kRtPlus = "rt_plus";
constexpr std::string_view kTitle = "title";
constexpr std::string_view kArtist = "artist";
constexpr std::string_view kPi = "pi";
constexpr std::string_view kPty = "pty";
constexpr std::string_view kCtUtc = "ct_utc";
constexpr std::string_view kAfKhz = "af_khz";
constexpr std::string_view kFreqIndex = "freq_index";
constexpr std::string_view kFicQuality = "fic_quality";
constexpr std::string_view kCnrDb = "cnr_db";
constexpr std::string_view kPlayingServiceId = "playing_service_id";
constexpr std::string_view kPlayingComponentId = "playing_component_id";
constexpr std::string_view kDynamicLabel = "dynamic_label";
constexpr std::string_view kDlPlus = "dl_plus";
constexpr std::string_view kSlideId = "slide_id";

/// Members of the service list and of the tuner requests.
constexpr std::string_view kServices = "services";
constexpr std::string_view kServiceId = "service_id";
constexpr std::string_view kComponentId = "component_id";
constexpr std::string_view kLabel = "label";
constexpr std::string_view kAntcap = "antcap";
constexpr std::string_view kDirection = "direction";

/// Members of the audio profile.
constexpr std::string_view kActiveSource = "active_source";
constexpr std::string_view kMaster = "master";
constexpr std::string_view kLeftDb = "left_db";
constexpr std::string_view kRightDb = "right_db";
constexpr std::string_view kEq = "eq";
constexpr std::string_view kGainDb = "gain_db";
constexpr std::string_view kCenterHz = "center_hz";
constexpr std::string_view kQ = "q";
constexpr std::string_view kEnhancements = "enhancements";
constexpr std::string_view kStereoLevel = "stereo_level";
constexpr std::string_view kBassLevel = "bass_level";

/// Members of the station list, of a station and of the list requests.
constexpr std::string_view kStations = "stations";
constexpr std::string_view kFmFrequencyKhz = "fm_frequency_khz";
constexpr std::string_view kDabFreqIndex = "dab_freq_index";
constexpr std::string_view kDabServiceId = "dab_service_id";
constexpr std::string_view kDabComponentId = "dab_component_id";
constexpr std::string_view kPresetSlot = "preset_slot";
constexpr std::string_view kIndex = "index";
constexpr std::string_view kFrom = "from";
constexpr std::string_view kTo = "to";
/// Member of the reset request.
constexpr std::string_view kConfirm = "confirm";

/// Members of the diagnostic report and of its checks.
constexpr std::string_view kOk = "ok";
constexpr std::string_view kPassed = "passed";
constexpr std::string_view kFailed = "failed";
constexpr std::string_view kSkipped = "skipped";
constexpr std::string_view kSerial = "serial";
constexpr std::string_view kFirmware = "firmware";
constexpr std::string_view kChecks = "checks";
constexpr std::string_view kSystem = "system";
constexpr std::string_view kName = "name";
constexpr std::string_view kDetail = "detail";

/// Members of its "firmware" object; "system" shares some.
constexpr std::string_view kVersion = "version";
constexpr std::string_view kIdf = "idf";
constexpr std::string_view kBuilt = "built";
constexpr std::string_view kResetReason = "reset_reason";
constexpr std::string_view kUptimeSeconds = "uptime_s";
constexpr std::string_view kHeapFree = "heap_free";
constexpr std::string_view kHeapMin = "heap_min";
constexpr std::string_view kPsramFree = "psram_free";

/// Members of its "system" object.
constexpr std::string_view kHeapMinFree = "heap_min_free";
constexpr std::string_view kHeapLargestBlock = "heap_largest_block";
constexpr std::string_view kPartition = "partition";
constexpr std::string_view kOtaPendingVerify = "ota_pending_verify";
constexpr std::string_view kSi4684Store = "si4684_store";
constexpr std::string_view kSi4684Embedded = "si4684_embedded";
constexpr std::string_view kStackMinFree = "stack_min_free";
constexpr std::string_view kPower = "power";
constexpr std::string_view kValid = "valid";
constexpr std::string_view kMillivolts = "mv";
constexpr std::string_view kPercent = "percent";
constexpr std::string_view kChargerStatus = "bq_status";
constexpr std::string_view kChargerFault = "bq_fault";

/// Members of the Wi-Fi requests and answers.
constexpr std::string_view kSsid = "ssid";
constexpr std::string_view kPassword = "password";
constexpr std::string_view kRebootInSec = "reboot_in_sec";
constexpr std::string_view kNetworks = "networks";
constexpr std::string_view kRssiDbm = "rssi_dbm";
constexpr std::string_view kAuth = "auth";
constexpr std::string_view kChannel = "channel";

/// Member of the standby body.
constexpr std::string_view kState = "state";

/// Members of the sleep timer.
constexpr std::string_view kMinutes = "minutes";
constexpr std::string_view kActive = "active";
constexpr std::string_view kSecondsLeft = "seconds_left";

/// Members of the alarm table.
constexpr std::string_view kTimeValid = "time_valid";
constexpr std::string_view kLocalTime = "local_time";
constexpr std::string_view kAlarms = "alarms";

/// Members of the clock report.
constexpr std::string_view kSource = "source";
constexpr std::string_view kAgeSeconds = "age_s";
constexpr std::string_view kUtc = "utc";
constexpr std::string_view kLocal = "local";
constexpr std::string_view kWeekday = "weekday";
constexpr std::string_view kHour = "hour";
constexpr std::string_view kMinute = "minute";

/// Members of the scan answers.
constexpr std::string_view kSteps = "steps";
constexpr std::string_view kMaxSteps = "max_steps";
constexpr std::string_view kComplete = "complete";

/// Members of the alternate frequency following.
constexpr std::string_view kEnabled = "enabled";
/// Members of the levels and of the meters.
constexpr std::string_view kRadioInLeftDb = "radio_in_left_db";
constexpr std::string_view kRadioInRightDb = "radio_in_right_db";
constexpr std::string_view kBluetoothInLeftDb = "bluetooth_in_left_db";
constexpr std::string_view kBluetoothInRightDb = "bluetooth_in_right_db";
constexpr std::string_view kOutputLeftDb = "output_left_db";
constexpr std::string_view kOutputRightDb = "output_right_db";
constexpr std::string_view kRadio = "radio";
constexpr std::string_view kBt = "bt";
constexpr std::string_view kEsp32 = "esp32";
constexpr std::string_view kOutBt = "out_bt";
constexpr std::string_view kOutLine = "out_line";
constexpr std::string_view kBands = "bands";
/// Members of the board option bodies.
constexpr std::string_view kApplied = "applied";
constexpr std::string_view kOrigin = "origin";
constexpr std::string_view kStored = "stored";
constexpr std::string_view kRestart = "restart";

/// Member of the bridge body.
constexpr std::string_view kPeer = "peer";

/// Members of the preset bodies.
constexpr std::string_view kId = "id";
constexpr std::string_view kSlot = "slot";
constexpr std::string_view kStream = "stream";
constexpr std::string_view kFactory = "factory";
constexpr std::string_view kUser = "user";
constexpr std::string_view kDefaults = "defaults";
constexpr std::string_view kLast = "last";
/// Members of the DSP parameters.
constexpr std::string_view kValue = "value";
constexpr std::string_view kAddress = "address";
constexpr std::string_view kParams = "params";
/// Member of an enhancement level.
constexpr std::string_view kLevel = "level";
constexpr std::string_view kHunts = "hunts";
constexpr std::string_view kSwitches = "switches";
constexpr std::string_view kLastFromKhz = "last_from_khz";
constexpr std::string_view kLastToKhz = "last_to_khz";
constexpr std::string_view kDabHunts = "dab_hunts";
constexpr std::string_view kDabSwitches = "dab_switches";
constexpr std::string_view kDabReturnMin = "dab_return_min";
constexpr std::string_view kOnFmFallback = "on_fm_fallback";
constexpr std::string_view kDabReturns = "dab_returns";

/// Members of the signal quality.
constexpr std::string_view kLevelDbuv = "level_dbuv";
constexpr std::string_view kFibErrors = "fib_errors";
constexpr std::string_view kFicErrors = "fic_errors";
constexpr std::string_view kQuality = "quality";
constexpr std::string_view kGrade = "grade";

/// Members of the band sweep.
constexpr std::string_view kProgress = "progress";
constexpr std::string_view kPoints = "points";
constexpr std::string_view kFreqKhz = "freq_khz";

/// Members of the crystal calibration.
constexpr std::string_view kSecondFrequencyKhz = "second_frequency_khz";
constexpr std::string_view kInterrupt = "interrupt";
constexpr std::string_view kUnchanged = "unchanged";
constexpr std::string_view kRestore = "restore";
constexpr std::string_view kIbias = "ibias";
constexpr std::string_view kCtun = "ctun";
constexpr std::string_view kXtalFreqHz = "xtal_freq_hz";
constexpr std::string_view kPersisted = "persisted";

/// Members of the Bluetooth bodies.
constexpr std::string_view kPairing = "pairing";
constexpr std::string_view kA2dp = "a2dp";
constexpr std::string_view kDeviceName = "device_name";
constexpr std::string_view kAutoReconnect = "auto_reconnect";
constexpr std::string_view kDevices = "devices";
constexpr std::string_view kMac = "mac";
constexpr std::string_view kConfigured = "configured";
constexpr std::string_view kCodec = "codec";
constexpr std::string_view kCodecMask = "codec_mask";
constexpr std::string_view kTimes = "times";
constexpr std::string_view kSeconds = "seconds";
constexpr std::string_view kSave = "save";

/// What the Bluetooth module is doing.
constexpr std::string_view kJob = "job";
/// Whether the pairing was removed from the module.
constexpr std::string_view kUnpaired = "unpaired";
/// Members of the release manifest and of the version answer.
constexpr std::string_view kSchema = "schema";
constexpr std::string_view kBoard = "board";
constexpr std::string_view kProject = "project";
constexpr std::string_view kSha256 = "sha256";
constexpr std::string_view kRecovery = "recovery";
constexpr std::string_view kElfSha256 = "elf_sha256";
constexpr std::string_view kSize = "size";
constexpr std::string_view kUrl = "url";
constexpr std::string_view kNotes = "notes";
constexpr std::string_view kApproved = "approved";
constexpr std::string_view kReleased = "released";
constexpr std::string_view kTrial = "trial";
constexpr std::string_view kIp = "ip";
constexpr std::string_view kSafeAp = "safe_ap";
constexpr std::string_view kTrialAudioS = "trial_audio_s";
constexpr std::string_view kTrialRequiredS = "trial_required_s";
constexpr std::string_view kChecksPending = "checks_pending";
constexpr std::string_view kTrialWaiting = "trial_waiting";
constexpr std::string_view kSiteApproval = "site_approval";
constexpr std::string_view kSafeNetwork = "safe_network";
constexpr std::string_view kSafeNetworkReason = "safe_network_reason";
constexpr std::string_view kFeatures = "features";

}  // namespace api::keys

namespace api::tokens {

/// The application slots, as the version answer names them.
constexpr std::string_view kOta0 = "ota_0";
/// What the release site last answered.
constexpr std::string_view kNotChecked = "not_checked";
constexpr std::string_view kApproved = "approved";
constexpr std::string_view kReleased = "released";
constexpr std::string_view kNotListed = "not_listed";
constexpr std::string_view kUnreachable = "unreachable";
constexpr std::string_view kInvalid = "invalid";
constexpr std::string_view kOta1 = "ota_1";
/// Whether the safe image has the home network, and why not.
constexpr std::string_view kCopied = "copied";
constexpr std::string_view kNotCopied = "not_copied";
constexpr std::string_view kNotTried = "not_tried";
constexpr std::string_view kSsidTooLong = "ssid_too_long";
constexpr std::string_view kKeyIsHex64 = "key_is_hex64";

/// Value of "status" in an answer that reports a failure.
constexpr std::string_view kError = "error";
/// Values of "status" in the answers of success.
constexpr std::string_view kSaved = "saved";
constexpr std::string_view kPlaying = "playing";
constexpr std::string_view kRemoved = "removed";
constexpr std::string_view kReordered = "reordered";
constexpr std::string_view kTuned = "tuned";
constexpr std::string_view kReset = "reset";
/// Values of "status" of the analog domain routes.
constexpr std::string_view kOn = "on";
constexpr std::string_view kOff = "off";

/// A request that a later step serves.
constexpr std::string_view kAccepted = "accepted";
/// A listening command waiting for the analog side to come on.
constexpr std::string_view kStarting = "starting";
/// A stop waiting for the output to mute before the supplies go off.
constexpr std::string_view kStopping = "stopping";

/// A held sound: the "error", and the "reason" of each hold.
constexpr std::string_view kSoundHeld = "sound_held";
constexpr std::string_view kSleepFade = "sleep_fade";
constexpr std::string_view kDspDownload = "dsp_download";
constexpr std::string_view kOtaHold = "ota";
constexpr std::string_view kRestartPendingHold = "restart_pending";

/// Values of "band".
constexpr std::string_view kBandFm = "fm";
constexpr std::string_view kBandDab = "dab";
/// Values of "direction".
constexpr std::string_view kSeekUp = "up";
constexpr std::string_view kSeekDown = "down";
/// Values of "active_source".
constexpr std::string_view kSourceRadio = "radio";
constexpr std::string_view kSourceBluetooth = "bluetooth";
constexpr std::string_view kSourceBeep = "beep";

/// Values of "status" of a diagnostic check.
constexpr std::string_view kCheckPass = "pass";
constexpr std::string_view kCheckFail = "fail";
constexpr std::string_view kCheckSkip = "skip";

/// Reasons of a refused request.
constexpr std::string_view kInvalidJson = "invalid_json";
constexpr std::string_view kMissingField = "missing_field";
constexpr std::string_view kInvalidName = "invalid_name";
/// Reason of a route whose part this image does not compose yet.
constexpr std::string_view kNotComposed = "not_composed";
/// Reasons of a tuner failure.
constexpr std::string_view kNotBooted = "not_booted";
constexpr std::string_view kWrongBand = "wrong_band";
constexpr std::string_view kTuneFailed = "tune_failed";
constexpr std::string_view kServiceListEmpty = "service_list_empty";
constexpr std::string_view kInvalidInput = "invalid_input";
constexpr std::string_view kHardwareFailed = "hardware_failed";
constexpr std::string_view kTunerError = "tuner_error";
/// Reasons of the other failures.
constexpr std::string_view kStoreFailed = "store_failed";
constexpr std::string_view kValueNotCopyable = "value_not_copyable";
constexpr std::string_view kBusy = "busy";
constexpr std::string_view kAudioFailed = "audio_failed";
constexpr std::string_view kNotFound = "not_found";
constexpr std::string_view kTimeout = "timeout";
constexpr std::string_view kAnalogOff = "analog_off";
constexpr std::string_view kForbidden = "forbidden";
/// The board is about to reboot, so nothing new starts.
constexpr std::string_view kRestartPending = "restart_pending";
constexpr std::string_view kUnavailable = "unavailable";
constexpr std::string_view kRejected = "rejected";
/// Reasons of a refused change of the station list; with kNotFound.
constexpr std::string_view kFull = "full";
constexpr std::string_view kDuplicate = "duplicate";
constexpr std::string_view kSlotInUse = "slot_in_use";
constexpr std::string_view kPersistFailed = "persist_failed";
constexpr std::string_view kNotConfirmed = "not_confirmed";
constexpr std::string_view kNotUnreadable = "not_unreadable";
/// Reason of a saved station list that cannot be read.
constexpr std::string_view kStationsUnreadable = "stations_unreadable";
/// Reasons of a refused or failed analog command.
constexpr std::string_view kOtaInProgress = "ota_in_progress";
constexpr std::string_view kChargeNotSafe = "charge_not_safe";
constexpr std::string_view kPinError = "pin_error";
constexpr std::string_view kBatteryCritical = "battery_critical";
/// Reason of a format refused on a battery too low for it.
constexpr std::string_view kBatteryLow = "battery_low";

/// Reasons of the Wi-Fi routes.
constexpr std::string_view kInvalidSsid = "invalid_ssid";
constexpr std::string_view kInvalidPassword = "invalid_password";
constexpr std::string_view kScanFailed = "scan_failed";

/// Answers of the legacy firmware to the recovery.
constexpr std::string_view kRestartingIntoSafe =
    "restarting into the safe image";
constexpr std::string_view kNoSafeImageInOtherSlot =
    "no safe image in the other slot";

/// Value of "state" of a radio that waits muted; "on" is above.
constexpr std::string_view kStandby = "standby";
/// Reason of a measure that is not taken yet.
constexpr std::string_view kWarming = "warming";
/// Reason of a standby change the device refused.
constexpr std::string_view kDspFailed = "dsp_failed";

/// Values of "status" of the battery routes.
constexpr std::string_view kYes = "yes";
constexpr std::string_view kNo = "no";

/// Reasons of a refused sleep timer body.
constexpr std::string_view kEmptyBody = "empty_body";
constexpr std::string_view kInvalidMinutes = "invalid_minutes";

/// Reason of an operation this release does not offer.
constexpr std::string_view kNotAvailable = "not_available";

/// Reason of a time refused because a better source is setting it.
constexpr std::string_view kBetterSource = "better_source";

/// Status of a time the clock took.
constexpr std::string_view kOk = "ok";

/// Values of "status" of a station search.
constexpr std::string_view kFound = "found";
constexpr std::string_view kStationNotFound = "not_found";
/// Reason of a band the route does not serve.
constexpr std::string_view kInvalidBand = "invalid_band";

/// Values of "grade" of a signal.
constexpr std::string_view kGradeNone = "none";
constexpr std::string_view kGradePoor = "poor";
constexpr std::string_view kGradeFair = "fair";
constexpr std::string_view kGradeGood = "good";
constexpr std::string_view kGradeExcellent = "excellent";

/// Values of "state" of a band sweep.
constexpr std::string_view kSweepIdle = "idle";
constexpr std::string_view kSweepRunning = "running";
constexpr std::string_view kSweepDone = "done";
constexpr std::string_view kSweepFailed = "failed";
/// Value of "status" of an operation that goes on by itself.
constexpr std::string_view kStarted = "started";
/// Reason of a sweep that could not be started.
constexpr std::string_view kNoResource = "no_resource";
/// Reason of a slide that is not there.
constexpr std::string_view kNoSlide = "no_slide";

/// Value of "status" of a measure and words of its "restore".
constexpr std::string_view kMeasured = "measured";
/// Value of "status" of a calibration applied.
constexpr std::string_view kRecalibrated = "recalibrated";
constexpr std::string_view kRestoreOk = "ok";
constexpr std::string_view kRestoreFailed = "failed";
constexpr std::string_view kRestoreNone = "none";
/// Reasons of a crystal calibration that was not done.
constexpr std::string_view kListening = "listening";
constexpr std::string_view kWeakSignal = "weak_signal";
constexpr std::string_view kUnstable = "unstable";
constexpr std::string_view kStationsDisagree = "stations_disagree";
constexpr std::string_view kOutOfLimits = "out_of_limits";
constexpr std::string_view kBootFailed = "boot_failed";
constexpr std::string_view kNotMeasured = "not_measured";

/// Error of the meters when the DSP cannot be read.
constexpr std::string_view kDspUnavailable = "dsp_unavailable";

/// Reason of a parameter name that is not there.
constexpr std::string_view kUnknownParam = "unknown_param";

/// Reason of a refused change of the DSP features.
constexpr std::string_view kInvalidFeatures = "invalid_features";

/// Reason of a recall of an empty slot.
constexpr std::string_view kEmptySlot = "empty_slot";

/// Reasons of a bridge that cannot open.
constexpr std::string_view kNoMemory = "no_memory";
constexpr std::string_view kAlreadyOpen = "already_open";

/// Status of a board option that was stored.
constexpr std::string_view kStored = "stored";

/// Words of the A2DP state and codec, as the legacy firmware.
constexpr std::string_view kA2dpUnknown = "unknown";
constexpr std::string_view kA2dpUnsupported = "unsupported";
constexpr std::string_view kA2dpStandby = "standby";
constexpr std::string_view kA2dpConnecting = "connecting";
constexpr std::string_view kA2dpConnected = "connected";
constexpr std::string_view kA2dpStreaming = "streaming";
constexpr std::string_view kA2dpPaused = "paused";
constexpr std::string_view kSbc = "sbc";
constexpr std::string_view kAptx = "aptx";
constexpr std::string_view kAptxHd = "aptx-hd";
constexpr std::string_view kAptxLl = "aptx-ll";
constexpr std::string_view kAptxAdaptive = "aptx-adaptive";

/// Reasons of a Bluetooth module that did not do what was asked.
constexpr std::string_view kAtTimeout = "at_timeout";
constexpr std::string_view kAtError = "at_error";

/// Values of "status" of the Bluetooth commands.
constexpr std::string_view kPairingOpen = "pairing";
constexpr std::string_view kIdle = "idle";
constexpr std::string_view kCleared = "cleared";
constexpr std::string_view kEnabledModule = "enabled";
constexpr std::string_view kDisabledModule = "disabled";

/// Reason of a speaker address that cannot be read.
constexpr std::string_view kInvalidMac = "invalid_mac";

/// Values of "job" of the Bluetooth status.
constexpr std::string_view kJobNone = "none";
constexpr std::string_view kJobScan = "scan";
constexpr std::string_view kJobConnect = "connect";

}  // namespace api::tokens
