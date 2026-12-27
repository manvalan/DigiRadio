// uses-cert: stamp-file GOLD BC93-3445-550D-17EE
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

/// Member that tells whether the station is connected.
constexpr char kJsonWifiField[] = "wifi";

/// Member with the name of the Wi-Fi state.
constexpr char kJsonWifiStateField[] = "wifi_state";

/// Wi-Fi state value of a station that has joined.
constexpr char kJsonWifiStateConnected[] = "connected";

/// Wi-Fi state value of a station that has not joined yet.
constexpr char kJsonWifiStateConnecting[] = "connecting";

/// Wi-Fi state value when there are no credentials to join with.
constexpr char kJsonWifiStateNoCredentials[] = "no_credentials";

/// Member with the network stack and its failed starts.
constexpr char kJsonNetworkField[] = "network";

/// Member of "network" with the state of the stack.
constexpr char kJsonStackField[] = "stack";

/// Member of "network" with the failed starts of this boot.
constexpr char kJsonStackAttemptsField[] = "stack_attempts";

/// Values of the state of the stack.
constexpr char kJsonStackStarted[] = "started";
constexpr char kJsonStackFailed[] = "failed";
constexpr char kJsonStackRetrying[] = "retrying";

/// Wi-Fi state value when the network stack did not start.
constexpr char kJsonWifiStateStackError[] = "stack_error";

/// Field with the namespace the joined network comes from.
constexpr char kJsonWifiOriginField[] = "wifi_origin";

/// Value of "wifi_origin": the production credentials.
constexpr char kJsonOriginProduction[] = "production";

/// Value of "wifi_origin": the copy the safe image uses.
constexpr char kJsonOriginSafeCopy[] = "safe_copy";

/// Member with the HTTP state.
constexpr char kJsonHttpField[] = "http";

/// Member that tells whether the running image is confirmed.
constexpr char kJsonConfirmedField[] = "confirmed";

/// Member with the outcome of the last write of the boot history.
constexpr char kJsonHistoryWriteField[] = "history_write";

/// Member with the failure of the boot history, or null when none failed.
constexpr char kJsonHistoryErrorField[] = "history_error";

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

/// JSON literal of a value that is absent, such as an unreadable count.
constexpr char kJsonNull[] = "null";

/// History error value when the counter could not be read.
constexpr char kJsonHistoryReadFailed[] = "read_failed";

/// History error value when the counter could not be written.
constexpr char kJsonHistoryWriteFailed[] = "write_failed";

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

/// Member with the error code of a refused request.
constexpr char kJsonErrorField[] = "error";

/// Member with the human text of a refused request.
constexpr char kJsonMessageField[] = "message";

/// Member with the state of an accepted command.
constexpr char kJsonStatusField[] = "status";

/// "status" of the health card. It means "the HTTP service is alive" and
/// nothing else: the probe of the iOS app requires this exact value. It is
/// NOT a verdict on the board, and the confirm decision never reads it.
constexpr char kJsonStatusOk[] = "ok";

/// Member of the app: name and version of the firmware.
constexpr char kJsonFwField[] = "fw";

/// Member of the app: serial number of the board.
constexpr char kJsonSerialField[] = "serialNumber";

/// Member of the app: the whole EUI-64 of the board.
constexpr char kJsonEui64Field[] = "eui64";

/// Member of the app: the chips that have started.
constexpr char kJsonChipsField[] = "chips";

/// Chip flag of the radio receiver.
constexpr char kJsonChipSi4684[] = "si4684";

/// Chip flag of the audio processor.
constexpr char kJsonChipAdau1452[] = "adau1452";

/// Name the legacy app uses for the audio processor, an alias of adau1452.
constexpr char kJsonChipAdau1701Alias[] = "adau1701";

/// Chip flag of the Bluetooth module.
constexpr char kJsonChipBt1058[] = "bt1058";

/// Name the legacy app uses for the Bluetooth module, an alias of bt1058.
constexpr char kJsonChipBt1035Alias[] = "bt1035";

/// Status of an accepted image or recovery: the board restarts.
constexpr char kJsonStatusRestarting[] = "restarting";

/// Value of the status field of an image written by the upload.
constexpr char kJsonStatusStored[] = "stored";

/// Field with the seconds before the restart into the new image.
constexpr char kJsonRebootSecField[] = "reboot_sec";

/// Error code: the production image runs and no safe image is reachable.
constexpr char kErrorRebootIntoSafe[] = "reboot_into_safe_first";

/// Text of the error code reboot_into_safe_first.
constexpr char kMessageRebootIntoSafe[] = "riavvia nella build sicura";

/// Error code: no safe image is on the flash to boot.
constexpr char kErrorNoSafeImage[] = "no_safe_image";

/// Text of the error code no_safe_image.
constexpr char kMessageNoSafeImage[] = "nessuna immagine sicura da avviare";

/// Error code: the upload declares no length.
constexpr char kErrorSizeMissing[] = "size_missing";

/// Text of the error code size_missing.
constexpr char kMessageSizeMissing[] =
    "dimensione immagine assente o zero";

/// Error code: the image is larger than the slot.
constexpr char kErrorSizeTooLarge[] = "size_too_large";

/// Text of the error code size_too_large.
constexpr char kMessageSizeTooLarge[] = "immagine oltre la capacita dello slot";

/// Error code: the target slot changed between the choice and the write.
constexpr char kErrorTargetChanged[] = "target_changed";

/// Text of the error code target_changed.
constexpr char kMessageTargetChanged[] = "slot di destinazione cambiato";

/// Error code: a slot of the flash could not be read.
constexpr char kErrorSlotTableFailed[] = "slot_table_failed";

/// Text of the error code slot_table_failed.
constexpr char kMessageSlotTableFailed[] = "lettura della tabella degli slot";

/// Error code: the slot table describes an impossible layout.
constexpr char kErrorSlotTableInvalid[] = "slot_table_invalid";

/// Text of the error code slot_table_invalid.
constexpr char kMessageSlotTableInvalid[] = "tabella degli slot non valida";

/// Error code: the image could not be stored.
constexpr char kErrorWriteFailed[] = "write_failed";

/// Text of the error code write_failed.
constexpr char kMessageWriteFailed[] = "scrittura del firmware fallita";

/// Error code: the chosen slot could not be selected for the next boot.
constexpr char kErrorActivationFailed[] = "activation_failed";

/// Text of the error code activation_failed.
constexpr char kMessageActivationFailed[] = "impossibile scegliere lo slot";

/// Error code: the body stopped before the declared length.
constexpr char kErrorBodyIncomplete[] = "body_incomplete";

/// Text of the error code body_incomplete.
constexpr char kMessageBodyIncomplete[] = "corpo della richiesta incompleto";

/// Error code: the body is longer than its declared length.
constexpr char kErrorBodyOverrun[] = "body_overrun";

/// Text of the error code body_overrun.
constexpr char kMessageBodyOverrun[] = "corpo oltre la dimensione dichiarata";

/// Error code: a restart is already programmed, nothing new may start.
constexpr char kErrorRestartPending[] = "restart_pending";

/// Text of the error code restart_pending.
constexpr char kMessageRestartPending[] = "riavvio già programmato";

/// Error code: the board runs on a low battery, no update may start.
constexpr char kErrorBatteryLow[] = "battery_low";

/// Text of the error code battery_low.
constexpr char kMessageBatteryLow[] =
    "batteria scarica: collega l'USB prima di aggiornare";

/// Error code: the recovery image is being installed, no update may start.
constexpr char kErrorRecoveryInstalling[] = "recovery_installing";

/// Text of the error code recovery_installing.
constexpr char kMessageRecoveryInstalling[] =
    "installazione del recupero in corso: riprova dopo";

/// Name of the member with the signal of the joined node, in dBm.
constexpr char kJsonRssiField[] = "rssi";

/// Name of the member with the address of the joined node.
constexpr char kJsonBssidField[] = "bssid";

/// Name of the member with the radio channel of the joined node.
constexpr char kJsonChannelField[] = "channel";

/// Name of the member with the number of roaming moves.
constexpr char kJsonRoamMovesField[] = "roam_moves";

/// Name of the member with the last roaming failure.
constexpr char kJsonRoamErrorField[] = "roam_error";

/// Name of a failed scan.
constexpr char kJsonScanFailed[] = "scan_failed";

/// Name of a refused move to another node.
constexpr char kJsonRoamFailed[] = "roam_failed";

/// Name of the member with the state of the maintenance BLE.
constexpr char kJsonBleField[] = "ble";

/// Names of the states of the maintenance BLE, in the order of BleStatus.
constexpr char kJsonBleNotStarted[] = "not_started";
constexpr char kJsonBleNoPassword[] = "no_password";
constexpr char kJsonBleRecordCorrupt[] = "record_corrupt";
constexpr char kJsonBleStoreUnreadable[] = "store_unreadable";
constexpr char kJsonBleTransportFailed[] = "transport_failed";
constexpr char kJsonBleRunning[] = "running";
constexpr char kJsonBleLocked[] = "locked";
constexpr char kJsonBleStopped[] = "stopped";
constexpr char kJsonBleNoEventLoop[] = "no_event_loop";

/// Name of the member with the state of the Bluetooth module.
constexpr char kJsonBtField[] = "bt";

/// Member of "bt" with the PROFILE the module had before it was written.
constexpr char kJsonProfileBeforeField[] = "profile_before";
/// Members of "bt" about the stream the module told.
constexpr char kJsonI2sRateField[] = "i2s_rate_hz";
constexpr char kJsonA2dpRateField[] = "a2dp_rate_hz";
constexpr char kJsonCodecField[] = "codec";
constexpr char kJsonEarlyStreamField[] = "streaming_before_dsp";
constexpr char kJsonDiscardedField[] = "discarded_lines";
/// Names of the codecs, as "codec" writes them.
/// The speaker on the "bt" card.
constexpr char kJsonSpeakerField[] = "speaker";
constexpr char kJsonSpeakerSinceField[] = "speaker_since_ms";
constexpr char kJsonSpeakerUnknown[] = "unknown";
constexpr char kJsonSpeakerNone[] = "none";
constexpr char kJsonSpeakerLinked[] = "linked";
constexpr char kJsonSpeakerListening[] = "listening";
constexpr char kJsonSpeakerPaused[] = "paused";
constexpr char kJsonCodecSbc[] = "sbc";
constexpr char kJsonCodecAac[] = "aac";

/// Names of the states of the Bluetooth module, in the order of BtStatus.
constexpr char kJsonBtNotStarted[] = "not_started";
constexpr char kJsonBtAnalogOff[] = "analog_off";
constexpr char kJsonBtResetting[] = "resetting";
constexpr char kJsonBtWaitingModule[] = "waiting";
constexpr char kJsonBtWaitingDsp[] = "waiting_dsp";
constexpr char kJsonBtConfiguring[] = "configuring";
constexpr char kJsonBtReady[] = "ready";
constexpr char kJsonBtNoAnswer[] = "no_answer";
constexpr char kJsonBtSettingsNotPersisted[] = "settings_not_persisted";
constexpr char kJsonBtSettingsRefused[] = "settings_refused";
constexpr char kJsonBtRoleUnsupported[] = "role_unsupported";
constexpr char kJsonBtStopped[] = "stopped";

/// Name of the health member about the confirmation of the image.
constexpr char kJsonConfirmField[] = "confirm";

/// Seconds of analog-on time matured for the confirmation.
constexpr char kJsonConfirmWindowField[] = "confirm_window_s";

/// Member with the consent to confirm the running image.
constexpr char kJsonConfirmConsentField[] = "confirm_consent";

/// Member with who gave the consent in force.
constexpr char kJsonConfirmConsentFromField[] = "confirm_consent_from";

/// Nobody: the consent is withheld.
constexpr char kJsonConsentFromNone[] = "none";

/// The owner, on the consent route.
constexpr char kJsonConsentFromLocal[] = "local";

/// The yes of the release site.
constexpr char kJsonConsentFromSite[] = "site";

/// Member with the write that marks the boot as stable.
constexpr char kJsonConfirmStableWriteField[] = "confirm_stable_write";

/// Member with the answer of the release site about the running image.
constexpr char kJsonConfirmSiteField[] = "confirm_site";

/// Member with what is wrong with the confirmation of the running image.
constexpr char kJsonConfirmFaultField[] = "confirm_fault";

/// Nothing is wrong.
constexpr char kJsonConfirmFaultNone[] = "none";

/// A Required check was not registered, or its registration was refused.
constexpr char kJsonConfirmFaultMissing[] = "missing_required";

/// The rejection failed: nothing more is tried until the next boot.
constexpr char kJsonConfirmFaultReject[] = "reject_failed";

/// The site has not been asked in this boot.
constexpr char kJsonSiteNotAsked[] = "not_asked";

/// The site approved the running image and the consent was given.
constexpr char kJsonSiteApproved[] = "approved";

/// The site was asked and gave no consent.
constexpr char kJsonSiteWithheld[] = "withheld";

/// The site released the running image and the consent was given for it.
constexpr char kJsonSiteReleased[] = "released";

/// Member of the confirm section: the scope of the consent in force.
constexpr char kJsonConfirmScopeField[] = "confirm_scope";

/// Member of the confirm section: what the trial waits for.
constexpr char kJsonConfirmWaitingField[] = "confirm_waiting";

/// Words of ConsentScope, in its order.
constexpr char kJsonScopeTrial[] = "trial";
constexpr char kJsonScopeRelease[] = "release";

/// Words of TrialWaiting, in its order.
constexpr char kJsonWaitingNone[] = "none";
constexpr char kJsonWaitingListening[] = "listening";
constexpr char kJsonWaitingChecks[] = "checks";
constexpr char kJsonWaitingBoot[] = "boot";
constexpr char kJsonWaitingSite[] = "site";

/// Stable write not tried yet: the stable uptime is not reached.
constexpr char kJsonStablePending[] = "pending";

/// Stable write refused by the storage; it is tried again at every tick.
constexpr char kJsonStableFailed[] = "failed";

/// Stable write done.
constexpr char kJsonStableRecorded[] = "recorded";

/// Consent value while nobody has given it for the running image.
constexpr char kJsonConsentWithheld[] = "withheld";

/// Consent value once it was given for the running image.
constexpr char kJsonConsentGranted[] = "granted";

/// Error code: the consent could not be stored.
constexpr char kErrorConsentNotStored[] = "consent_not_stored";

/// Text of the error code consent_not_stored.
constexpr char kMessageConsentNotStored[] = "consenso non salvato";

/// Error code: the hour or a check is not matured yet.
constexpr char kErrorConsentNotReady[] = "not_ready";

/// Text of the error code not_ready.
constexpr char kMessageConsentNotReady[] =
    "servono un'ora con analogico acceso e tutti i controlli superati";

/// Error code: the running image is already confirmed.
constexpr char kErrorAlreadyConfirmed[] = "already_confirmed";

/// Text of the error code already_confirmed.
constexpr char kMessageAlreadyConfirmed[] = "immagine gia confermata";

/// Error code: the body names no consent.
constexpr char kErrorBadConsent[] = "bad_consent";

/// Text of the error code bad_consent.
constexpr char kMessageBadConsent[] = "corpo ammesso: granted o withheld";

/// Digits of an address, in lower case.
constexpr char kJsonHexDigits[] = "0123456789abcdef";

/// Separator between the bytes of an address.
constexpr char kJsonAddressSeparator = ':';

/// Bits of one hexadecimal digit.
constexpr unsigned kJsonNibbleBits = 4;

/// Mask of one hexadecimal digit.
constexpr unsigned kJsonNibbleMask = 15;

/// Start of the escape of a control character, before its two digits.
constexpr char kJsonUnicodePrefix[] = "\\u00";

/// First character a JSON string may hold as it is; those below are
/// control characters.
constexpr unsigned char kJsonFirstPlain = 0x20;

/// Member of the health card about the copy of the network, and its fields.
constexpr char kJsonSafeCopyField[] = "safe_copy";
constexpr char kJsonCopiedField[] = "copied";
constexpr char kJsonReasonField[] = "reason";

/// The states of the copy, as the health card names them.
constexpr char kJsonCopyNotSettled[] = "not_settled";
constexpr char kJsonCopyCopied[] = "copied";
constexpr char kJsonCopySameAlready[] = "same_already";
constexpr char kJsonCopyTooLong[] = "too_long";
constexpr char kJsonCopyOtaInProgress[] = "ota_in_progress";
constexpr char kJsonCopyStoreFailed[] = "store_failed";
constexpr char kJsonCopySafeKept[] = "safe_kept";

}  // namespace boot
