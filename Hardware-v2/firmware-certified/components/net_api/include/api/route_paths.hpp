// uses-cert: stamp-file GOLD 9D55-FA2B-617D-BDFF
/// @file
/// Paths of the application API and the sizes of its route tables.
#pragma once

#include <cstddef>

namespace api {

/// State of the tuner.
constexpr char kTunerStatusPath[] = "/api/tuner/status";

/// DAB programmes of the ensemble.
constexpr char kTunerServicesPath[] = "/api/tuner/services";

/// Tuning command.
constexpr char kTunerTunePath[] = "/api/tuner/tune";

/// Playing command.
constexpr char kTunerPlayPath[] = "/api/tuner/play";

/// Seeking command.
constexpr char kTunerSeekPath[] = "/api/tuner/seek";

/// Audio profile, read and written.
constexpr char kAudioProfilePath[] = "/api/audio/profile";

/// Saved stations, listed and added to.
constexpr char kStationsPath[] = "/api/stations";

/// Deleting a saved station.
constexpr char kStationsRemovePath[] = "/api/stations/remove";

/// Moving a saved station.
constexpr char kStationsReorderPath[] = "/api/stations/reorder";

/// Resetting a list of saved stations that cannot be read.
constexpr char kStationsResetPath[] = "/api/stations/reset";

/// Recalling a saved station.
constexpr char kStationsTunePath[] = "/api/stations/tune";

/// Diagnostics report.
constexpr char kDiagPath[] = "/api/diag";

/// Powers the analog domain on.
constexpr char kAnalogOnPath[] = "/api/analog/on";

/// Powers the analog domain off.
constexpr char kAnalogOffPath[] = "/api/analog/off";

/// Stores that the analog domain powers on by itself after boot.
constexpr char kAnalogAutoOnPath[] = "/api/analog/auto/on";

/// Stores that only a command powers the analog domain on.
constexpr char kAnalogAutoOffPath[] = "/api/analog/auto/off";

/// POST: the stop of a person, muted before the supplies go off.
constexpr char kListenStopPath[] = "/api/listen/stop";

/// Stores new Wi-Fi credentials.
constexpr char kWifiPath[] = "/api/wifi";

/// Lists the networks nearby.
constexpr char kWifiScanPath[] = "/api/wifi/scan";

/// Forgets the Wi-Fi credentials.
constexpr char kWifiResetPath[] = "/api/wifi/reset";

/// Boots the safe image, under the path of the legacy firmware.
constexpr char kSystemSafePath[] = "/api/system/safe";

/// The running image and what the radio serves.
constexpr char kSystemVersionPath[] = "/api/system/version";

/// Soft standby, read and changed.
constexpr char kSystemPowerPath[] = "/api/system/power";

/// The battery as the gauge and the charger see it.
constexpr char kSystemBatteryPath[] = "/api/system/battery";

/// The electrical figures, measured and estimated, and their history.
constexpr char kSystemElectricalPath[] = "/api/system/electrical";

/// The commanded format of a missing filesystem.
constexpr char kFsFormatPath[] = "/api/fs/format";

/// Declares that a battery is fitted.
constexpr char kBatteryYesPath[] = "/api/battery/fitted/yes";

/// Declares that no battery is fitted.
constexpr char kBatteryNoPath[] = "/api/battery/fitted/no";

/// Sleep timer, read and driven.
constexpr char kSystemSleepPath[] = "/api/system/sleep";

/// Alarm table, read and replaced.
constexpr char kAlarmsPath[] = "/api/alarms";

/// Clock of the device, read and set.
constexpr char kClockPath[] = "/api/clock";

/// Searches one station.
constexpr char kTunerScanPath[] = "/api/tuner/scan";

/// The page of the board, for a browser.
constexpr char kPagePath[] = "/";

/// The page that updates the radio from the site.
constexpr char kUpdatePath[] = "/update";

/// The page that gives the radio its Wi-Fi network.
constexpr char kSetupPath[] = "/setup";

/// Lists the stations of a band.
constexpr char kTunerFullScanPath[] = "/api/tuner/scan/full";

/// Alternate frequency following, read and changed.
constexpr char kTunerAfPath[] = "/api/tuner/af";

/// Quality of the signal.
constexpr char kTunerSignalPath[] = "/api/tuner/signal";

/// Band sweep, started and read.
constexpr char kTunerSpectrumPath[] = "/api/tuner/spectrum";

/// Picture of the playing DAB service.
constexpr char kTunerSlidePath[] = "/api/tuner/slide";

/// Stores the antenna capacitor of a band.
constexpr char kTunerAntennaPath[] = "/api/tuner/calibrate-antenna";

/// Curve of the DAB antenna: started and read, then cancelled, applied or
/// put back to the factory line.
constexpr char kTunerCurvePath[] = "/api/tuner/antenna-curve";
constexpr char kTunerCurveCancelPath[] = "/api/tuner/antenna-curve/cancel";
constexpr char kTunerCurveApplyPath[] = "/api/tuner/antenna-curve/apply";
constexpr char kTunerCurveFactoryPath[] = "/api/tuner/antenna-curve/factory";

/// Crystal job: started and read, then cancelled, or the NVS record erased.
/// Its proposal is applied by kTunerXtalCalibratePath.
constexpr char kTunerXtalJobPath[] = "/api/tuner/xtal-job";
constexpr char kTunerXtalJobCancelPath[] = "/api/tuner/xtal-job/cancel";
constexpr char kTunerXtalJobFactoryPath[] = "/api/tuner/xtal-job/factory";

/// Measures the crystal against stations.
constexpr char kTunerXtalMeasurePath[] = "/api/tuner/xtal-measure";

/// Applies and saves a measured crystal calibration.
constexpr char kTunerXtalCalibratePath[] = "/api/tuner/xtal-calibrate";

/// Stereo enhancement level.
constexpr char kStereoEnhancePath[] = "/api/audio/stereo-enhance";

/// Bass enhancement level.
constexpr char kBassEnhancePath[] = "/api/audio/bass-enhance";

/// Test tone, on or off.
constexpr char kBeepPath[] = "/api/audio/beep";

/// Factory sound.
constexpr char kAudioResetPath[] = "/api/audio/reset";

/// Levels of the sound.
constexpr char kAudioLevelsPath[] = "/api/audio/levels";

/// Meters and analyser of the DSP.
constexpr char kDspVuPath[] = "/api/dsp/vu";

/// Named DSP cells, listed.
constexpr char kDspParamsPath[] = "/api/dsp/params";

/// One DSP cell, written.
constexpr char kDspParamPath[] = "/api/dsp/param";

/// DSP features, shown and changed.
constexpr char kDspFeaturesPath[] = "/api/dsp/features";

/// Sound presets, listed.
constexpr char kPresetsPath[] = "/api/audio/presets";

/// A sound preset, recalled.
constexpr char kPresetApplyPath[] = "/api/audio/presets/apply";

/// A user preset, saved.
constexpr char kPresetSavePath[] = "/api/audio/presets/save";

/// A user preset, erased.
constexpr char kPresetDeletePath[] = "/api/audio/presets/delete";

/// Default presets of the sources.
constexpr char kPresetDefaultsPath[] = "/api/audio/presets/defaults";

/// The SigmaStudio+ bridge, opened.
constexpr char kBridgeOnPath[] = "/api/dsp/bridge/on";

/// The SigmaStudio+ bridge, closed.
constexpr char kBridgeOffPath[] = "/api/dsp/bridge/off";

/// The ESP32 I2S option of the board, shown.
constexpr char kEspI2sPath[] = "/api/board/esp-i2s";

/// The ESP32 I2S option, stored as on.
constexpr char kEspI2sOnPath[] = "/api/board/esp-i2s/on";

/// The ESP32 I2S option, stored as off.
constexpr char kEspI2sOffPath[] = "/api/board/esp-i2s/off";

/// The mixer, read and changed.
constexpr char kAudioMixerPath[] = "/api/audio/mixer";

/// The scenes of the v6 mixer, listed, applied, saved and emptied.
constexpr char kMixerScenesPath[] = "/api/audio/mixer/scenes";

/// The v6 equalizer and its presets.
constexpr char kAudioEqPath[] = "/api/audio/eq";

/// Power and correction of the speaker's output.
constexpr char kOutputSpeakerPath[] = "/api/audio/output/bt_speaker";

/// Power, correction and delay of the optical output.
constexpr char kOutputToslinkPath[] = "/api/audio/output/toslink";

/// Power and correction of the ESP32 output.
constexpr char kOutputEsp32Path[] = "/api/audio/output/esp32";

/// State of the Bluetooth module.
constexpr char kBtStatusPath[] = "/api/bluetooth/status";

/// Paired devices.
constexpr char kBtPairedPath[] = "/api/bluetooth/paired";

/// Negotiated codec, and the codecs admitted.
constexpr char kBtCodecPath[] = "/api/bluetooth/a2dp-codec";

/// Saved speaker.
constexpr char kBtSpeakerPath[] = "/api/bluetooth/speaker";

/// Opens the pairing window.
constexpr char kBtPairPath[] = "/api/bluetooth/pair";

/// Closes the pairing window.
constexpr char kBtPairStopPath[] = "/api/bluetooth/pair/stop";

/// Drops the connection.
constexpr char kBtDisconnectPath[] = "/api/bluetooth/disconnect";

/// Reconnection attempts.
constexpr char kBtAutoReconnectPath[] = "/api/bluetooth/auto-reconnect";

/// Switches the Bluetooth module on.
constexpr char kBtEnablePath[] = "/api/bluetooth/enable";

/// Switches the Bluetooth module off.
constexpr char kBtDisablePath[] = "/api/bluetooth/disable";

/// Searches for speakers.
constexpr char kBtScanPath[] = "/api/bluetooth/scan";

/// Connects to a speaker.
constexpr char kBtConnectPath[] = "/api/bluetooth/connect";

/// Connects to the saved speaker.
constexpr char kBtReconnectPath[] = "/api/bluetooth/reconnect";

/// Self boot EEPROM of the DSP: what is known of it.
constexpr char kDspEepromPath[] = "/api/dsp/eeprom";

/// Reading and comparing the EEPROM of the DSP.
constexpr char kDspEepromReadPath[] = "/api/dsp/eeprom/read";

/// Rows of the tuner routes answered on the server task.
constexpr std::size_t kTunerRouteCount = 4;

/// Rows of the audio routes.
constexpr std::size_t kAudioRouteCount = 2;

/// Rows of the station routes.
constexpr std::size_t kStationRouteCount = 6;

/// Rows of the diagnostics routes.
constexpr std::size_t kDiagRouteCount = 1;

/// Rows of the analog routes.
constexpr std::size_t kAnalogRouteCount = 5;

/// Rows of the Wi-Fi routes answered on the server task.
constexpr std::size_t kWifiRouteCount = 2;

/// Rows of the system routes answered on the server task.
constexpr std::size_t kSystemControlRouteCount = 6;

/// Rows of the battery reading.
constexpr std::size_t kBatteryRouteCount = 1;

/// Rows of the electrical reading.
constexpr std::size_t kElectricalRouteCount = 1;

/// Rows of the filesystem routes.
constexpr std::size_t kFsRouteCount = 1;

/// Rows of the Wi-Fi and system routes answered on the server task.
constexpr std::size_t kSystemRouteCount =
    kWifiRouteCount + kSystemControlRouteCount + kBatteryRouteCount +
    kElectricalRouteCount + kFsRouteCount;

/// Rows of the sleep timer routes.
constexpr std::size_t kSleepRouteCount = 2;

/// Rows of the alarm routes.
constexpr std::size_t kAlarmRouteCount = 2;

/// Rows of the sleep timer and alarm routes.
constexpr std::size_t kSleepAlarmRouteCount =
    kSleepRouteCount + kAlarmRouteCount;

/// Rows of the clock routes.
constexpr std::size_t kClockRouteCount = 2;

/// Rows of the timer and clock routes.
constexpr std::size_t kTimerRouteCount =
    kSleepAlarmRouteCount + kClockRouteCount;

/// Rows of the extended radio routes answered on the server task.
constexpr std::size_t kRadioRouteCount = 15;

/// Rows of the audio and DSP routes.
constexpr std::size_t kDspRouteCount = 22;

/// Rows of the scenes of the v6 mixer: one for each method.
constexpr std::size_t kSceneRouteCount = 4;

/// Rows of the v6 equalizer: one for each method.
constexpr std::size_t kEqualizerRouteCount = 4;

/// Rows of the three outputs: a read and a write each.
constexpr std::size_t kOutputRouteCount = 6;

/// Rows of the routes of the v6 sound besides the mixer.
constexpr std::size_t kSoundV6RouteCount =
    kSceneRouteCount + kEqualizerRouteCount + kOutputRouteCount;

/// Rows of the routes of the DSP EEPROM.
constexpr std::size_t kDspEepromRouteCount = 2;

/// Rows of the Bluetooth routes answered on the server task.
constexpr std::size_t kBluetoothRouteCount = 11;

/// Rows of the routes that send a binary body in blocks.
constexpr std::size_t kSlideRouteCount = 1;

/// Rows of the routes that send a page.
constexpr std::size_t kPageRouteCount = 3;

/// Rows of the Wi-Fi routes completed by the long worker.
constexpr std::size_t kWifiLongRouteCount = 1;

/// Rows of the radio routes completed by the long worker.
constexpr std::size_t kTunerLongRouteCount = 5;

/// Rows of the Bluetooth routes completed by the long worker.
constexpr std::size_t kBluetoothLongRouteCount = 5;

/// Rows of the routes completed by the long worker.
constexpr std::size_t kLongRouteCount =
    kWifiLongRouteCount + kTunerLongRouteCount + kBluetoothLongRouteCount;

/// Rows answered on the server task.
constexpr std::size_t kEndpointRouteCount =
    kTunerRouteCount + kAudioRouteCount + kStationRouteCount +
    kDiagRouteCount + kAnalogRouteCount + kSystemRouteCount +
    kTimerRouteCount + kRadioRouteCount + kDspRouteCount +
    kDspEepromRouteCount + kBluetoothRouteCount + kSoundV6RouteCount;

/// Rows of all the route tables. The HTTP server keeps one slot for each.
constexpr std::size_t kApiRouteCount =
    kEndpointRouteCount + kSlideRouteCount + kPageRouteCount +
    kLongRouteCount;

}  // namespace api
