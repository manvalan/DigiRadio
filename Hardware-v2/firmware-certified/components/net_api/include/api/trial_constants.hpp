// uses-cert: stamp-file GOLD BFA2-02D4-6180-26C1
/// @file
/// Paths, names and limits of the routes of the trial image of the
/// Si4684. Data only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "api/api_constants.hpp"

namespace api {

/// Writes shown for each band: as many as the radio keeps.
constexpr std::size_t kTrialWritesShown = 16;

/// The routes of the trial image; none is in the table of the release.
constexpr char kTrialPropertyPath[] = "/api/trial/property";
constexpr char kTrialTestRssiPath[] = "/api/trial/test-rssi";
constexpr char kTrialStatePath[] = "/api/trial/state";
constexpr char kTrialFactoryPath[] = "/api/trial/factory";
constexpr char kTrialSignalPath[] = "/api/trial/signal";
constexpr char kTrialPowerUpPath[] = "/api/trial/powerup";
constexpr char kTrialInjectionPath[] = "/api/trial/dab-injection";

/// Handlers of the trial routes: GET and PUT property, test-rssi, state,
/// factory, signal, GET and PUT powerup, GET and PUT dab-injection.
constexpr std::size_t kTrialRouteSlotsUsed = 10;

/// Names of the query and of the members of the bodies.
constexpr std::string_view kTrialAddrName = "addr";
constexpr std::string_view kTrialValueName = "value";
constexpr std::string_view kTrialHexName = "hex";
constexpr std::string_view kTrialBandName = "band";
constexpr std::string_view kTrialRssiQ8Name = "rssi_q8";
constexpr std::string_view kTrialRssiName = "rssi_dbuv";
constexpr std::string_view kTrialFallbackName = "fallback";
constexpr std::string_view kTrialFmName = "fm";
constexpr std::string_view kTrialDabName = "dab";
constexpr std::string_view kTrialFactoryName = "factory";

/// Members of the signal.
constexpr std::string_view kTrialRssi = "rssi";
constexpr std::string_view kTrialSnr = "snr";
constexpr std::string_view kTrialCnr = "cnr";
constexpr std::string_view kTrialFic = "fic";
constexpr std::string_view kTrialFibErrors = "fib_errors";
constexpr std::string_view kTrialFicErrors = "fic_errors";
constexpr std::string_view kTrialAcq = "acq";
constexpr std::string_view kTrialValid = "valid";
constexpr std::string_view kTrialFastDetect = "fast_detect";
constexpr std::string_view kTrialTuneIndex = "tune_index";
constexpr std::string_view kTrialFreqOffset = "freqoff_ppm";
constexpr std::string_view kTrialMultipath = "mult";

/// Members of POWER_UP.
constexpr std::string_view kTrialIbias = "ibias";
constexpr std::string_view kTrialIbiasRun = "ibias_run";
constexpr std::string_view kTrialCtun = "ctun";
constexpr std::string_view kTrialTrSize = "tr_size";
constexpr std::string_view kTrialArg9 = "arg9";
constexpr std::string_view kTrialNext = "next";
constexpr std::string_view kTrialPending = "pending";
constexpr std::string_view kTrialDiscarded = "discarded";
constexpr std::string_view kTrialError = "error";
constexpr std::string_view kTrialApplies = "applies";
constexpr std::string_view kTrialNextPowerOn = "next_power_on";

/// Largest value of a byte of POWER_UP.
constexpr std::int64_t kLargestByte = 0xFF;

/// The injection of the DAB tunes.
constexpr std::string_view kTrialMode = "mode";
constexpr std::string_view kTrialModeAuto = "auto";
constexpr std::string_view kTrialModeLow = "low";
constexpr std::string_view kTrialModeHigh = "high";

/// Injections: auto, low, high.
constexpr std::size_t kTrialInjectionModes = 3;

/// Errors of the trial routes.
constexpr std::string_view kTrialProtected = "protected_property";
constexpr std::string_view kTrialFull = "trial_full";
constexpr std::string_view kTrialBadAddress = "bad_address";
constexpr std::string_view kTrialBadBody = "bad_body";
constexpr std::string_view kTrialOutOfRange = "out_of_range";

/// How an address or a value is written: "0x" then hexadecimal, or
/// decimal.
constexpr std::string_view kHexPrefix = "0x";
constexpr int kTrialDecimalBase = 10;

/// Characters of "0x" and four hexadecimal digits.
constexpr std::size_t kHexTextChars = 6;

/// Largest value of 16 bits.
constexpr std::int64_t kLargestWord = 0xFFFF;

/// Units of 1/256 dBuV in one dBuV.
constexpr double kRssiQ8PerDb = 256.0;

/// Separators of a query: between pairs and between name and value.
constexpr char kTrialPairEnd = '&';
constexpr char kTrialPairValue = '=';

}  // namespace api
