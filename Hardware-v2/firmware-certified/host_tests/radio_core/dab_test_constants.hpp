// uses-cert: stamp-file GOLD B734-E875-0C17-C5BD
/// @file
/// Values that the DAB host tests expect, written from the legacy driver
/// and the Band III plan, not from the code under test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_service_list.hpp"
namespace radio_test {

/// First and last channel of the Band III plan.
constexpr std::size_t kFirstIndex = 0;
constexpr std::size_t kLastIndex = 37;
constexpr std::size_t kPastLastIndex = 38;
constexpr std::string_view kFirstName = "5A";
constexpr std::string_view kLastName = "13F";
constexpr core::Frequency<core::kHz> kFirstKhz{174928};
constexpr core::Frequency<core::kHz> kLastKhz{239200};

/// DAB_TUNE_FREQ of the last channel: opcode, injection 0, index 37, 0,
/// antenna capacitor 0 (automatic) as 16 bits.
constexpr std::array<std::uint8_t, 6> kTuneLastBytes = {
    0xB0, 0x00, 37, 0x00, 0x00, 0x00};

/// The same with low side (ARG1 = 1) and high side (ARG1 = 2) injection.
constexpr std::array<std::uint8_t, 6> kTuneLastLowBytes = {
    0xB0, 0x01, 37, 0x00, 0x00, 0x00};
constexpr std::array<std::uint8_t, 6> kTuneLastHighBytes = {
    0xB0, 0x02, 37, 0x00, 0x00, 0x00};

/// The same with ANTCAP 100 in its two bytes, low first.
constexpr std::uint16_t kDabForcedAntCap = 100;
constexpr std::array<std::uint8_t, 6> kTuneLastForcedBytes = {
    0xB0, 0x00, 37, 0x00, 100, 0x00};

/// DAB_DIGRAD_STATUS with STC_ACK (bit 0) and without it.
constexpr std::array<std::uint8_t, 2> kDigradAckBytes = {0xB2, 0x01};
constexpr std::array<std::uint8_t, 2> kDigradKeepBytes = {0xB2, 0x00};

/// GET_DIGITAL_SERVICE_LIST of the DAB list (SERTYPE 0).
constexpr std::array<std::uint8_t, 2> kServiceListBytes = {0x80, 0x00};

/// A service and one of its components.
constexpr radio::DabServiceId kServiceId{0x12345678};
constexpr radio::DabComponentId kComponentId{0x0000ABCD};

/// START (0x81) and STOP (0x82) of that audio service: SERTYPE 0, two zero
/// bytes, service id and component id, little-endian.
constexpr std::array<std::uint8_t, 12> kStartBytes = {
    0x81, 0x00, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12, 0xCD, 0xAB, 0x00, 0x00};
constexpr std::array<std::uint8_t, 12> kStopBytes = {
    0x82, 0x00, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12, 0xCD, 0xAB, 0x00, 0x00};

/// DAB_SET_FREQ_LIST: 38 channels of 4 bytes after a 4-byte header.
constexpr std::size_t kFreqListSize = 156;

/// Header (0xB8, count, 0, 0) and the first frequency, 174928 kHz.
constexpr std::array<std::uint8_t, 8> kFreqListStart = {
    0xB8, 38, 0x00, 0x00, 0x50, 0xAB, 0x02, 0x00};

/// Last frequency, 239200 kHz.
constexpr std::array<std::uint8_t, 4> kFreqListEnd = {
    0x60, 0xA6, 0x03, 0x00};

/// DIGRAD replies as read over SPI: lead-in, STATUS0-3, then from RESP4:
/// flags (FICERR bit 3, ACQ bit 2), RSSI -20, SNR -3, FIC quality 90,
/// CNR 25, FIB errors 0x0102, tuned frequency, tuned index 37.
constexpr std::array<std::uint8_t, 18> kDigradReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x0C, 0xEC, 0xFD,
    90,   25,   0x02, 0x01, 0x60, 0xA6, 0x03, 0x00, 37};

/// The same without any signal: flags and FIC quality zero.
constexpr std::array<std::uint8_t, 18> kDigradNoSignalReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0,    0,    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0};

/// The first reply cut before the tuned index.
constexpr std::array<std::uint8_t, 17> kShortDigradReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x0C, 0xEC, 0xFD,
    90,   25,   0x02, 0x01, 0x60, 0xA6, 0x03, 0x00};

/// The first reply up to FAST_DECT (RESP22): offset, antcap, CU level,
/// then FAST_DECT 7.
constexpr std::array<std::uint8_t, 24> kFullDigradReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x0C, 0xEC, 0xFD, 90, 25, 0x02,
    0x01, 0x60, 0xA6, 0x03, 0x00, 37,   0x00, 0x00, 0x00, 0x00, 0x00, 7};
constexpr std::uint8_t kFastDetect = 7;

/// Values written in kDigradReply.
constexpr std::int8_t kRssi = -20;
constexpr core::Level<core::dB> kSnr{-3};
constexpr core::Ratio<core::percent> kFicQuality{90};
constexpr core::Level<core::dB> kCnr{25};
constexpr std::uint16_t kFibErrors = 0x0102;
constexpr radio::DabChannelIndex kTunedIndex{37};

/// Service list payloads from RESP4: SIZE (of the payload after SIZE
/// itself, AN649 table 14), version,
/// number of services, three padding bytes, then the services.
constexpr std::array<std::uint8_t, 8> kEmptyList = {
    0x06, 0x00, 0x01, 0x00, 0, 0, 0, 0};

/// Fewer bytes than the header.
constexpr std::array<std::uint8_t, 4> kCutHeader = {0x06, 0x00, 0x01, 0x00};

/// SIZE says 9 bytes with its own two, 8 are there.
constexpr std::array<std::uint8_t, 8> kSizeAboveBytes = {
    0x07, 0x00, 0x01, 0x00, 0, 0, 0, 0};

/// SIZE smaller than the header itself.
constexpr std::array<std::uint8_t, 8> kSizeBelowHeader = {
    0x05, 0x00, 0x01, 0x00, 0, 0, 0, 0};

/// One byte more than the longest list: 8 + 32 * (24 + 15 * 4) = 2696.
constexpr std::size_t kTooLongListBytes = 2697;
constexpr std::array<std::uint8_t, 8> kTooLongListHeader = {
    0x87, 0x0A, 0x01, 0x00, 0, 0, 0, 0};

/// Two services: "Radio Uno" with two components (the high bits of the
/// count byte set), then one with a full label and no component.
constexpr std::array<std::uint8_t, 64> kTwoServices = {
    0x3E, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x34, 0x12, 0x20, 0xD2, 0x01, 0x32, 0x00, 0x00,
    0x52, 0x61, 0x64, 0x69, 0x6F, 0x20, 0x55, 0x6E,
    0x6F, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x05, 0x00, 0x00, 0x00, 0x34, 0x12, 0x00, 0x00,
    0x78, 0x56, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x53, 0x69, 0x78, 0x74, 0x65, 0x65, 0x6E, 0x20,
    0x63, 0x68, 0x61, 0x72, 0x73, 0x20, 0x6F, 0x6B};

/// Count says two services, only one is there.
constexpr std::array<std::uint8_t, 40> kCutRecord = {
    0x26, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x34, 0x12, 0x20, 0xD2, 0x01, 0x32, 0x00, 0x00,
    0x52, 0x61, 0x64, 0x69, 0x6F, 0x20, 0x55, 0x6E,
    0x6F, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x05, 0x00, 0x00, 0x00, 0x34, 0x12, 0x00, 0x00};

/// The record announces two components, only one is there.
constexpr std::array<std::uint8_t, 36> kCutComponents = {
    0x22, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x34, 0x12, 0x20, 0xD2, 0x01, 0x32, 0x00, 0x00,
    0x52, 0x61, 0x64, 0x69, 0x6F, 0x20, 0x55, 0x6E,
    0x6F, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x05, 0x00, 0x00, 0x00};

/// What kTwoServices holds.
constexpr radio::DabServiceId kFirstServiceId{0xD2201234};
constexpr radio::DabServiceId kSecondServiceId{0x00005678};
constexpr radio::DabServiceType kFirstServiceType{1};
constexpr std::string_view kFirstLabel = "Radio Uno";
constexpr std::string_view kSecondLabel = "Sixteen chars ok";
constexpr std::array<radio::DabComponentId, 2> kFirstComponents = {
    radio::DabComponentId{0x0005}, radio::DabComponentId{0x1234}};

/// Header of a list of `count` services without components, and the sizes
/// that go with 32 and 33 of them (8 + count * 24).
constexpr std::array<std::uint8_t, 8> kMostServicesHeader = {
    0x06, 0x03, 0x01, 0x00, 32, 0, 0, 0};
constexpr std::array<std::uint8_t, 8> kTooManyServicesHeader = {
    0x1E, 0x03, 0x01, 0x00, 33, 0, 0, 0};
constexpr std::size_t kMostServices = 32;
constexpr std::size_t kMostServicesBytes = 776;
constexpr std::size_t kTooManyServicesBytes = 800;

}  // namespace radio_test
