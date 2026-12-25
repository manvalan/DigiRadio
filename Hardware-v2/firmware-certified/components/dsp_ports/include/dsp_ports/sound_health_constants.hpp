// uses-cert: stamp-file GOLD D854-1F0A-D036-72BC
/// @file
/// Words of the health part of the sound. Values only.
#pragma once

#include <array>
#include <string_view>

namespace dsp_ports {

constexpr std::string_view kSoundPartName = "sound";
constexpr std::string_view kSoundLoadField = "load";
constexpr std::string_view kSoundWriteField = "write";
constexpr std::string_view kSoundRecordsField = "records";

/// Every record of the user is empty or whole.
constexpr std::string_view kSoundRecordsOk = "ok";

/// In the order of StoredCondition.
constexpr std::array<std::string_view, 6> kStoredWords{
    "unread", "empty", "saved", "corrupt", "newer_version", "read_failed"};

/// In the order of ActiveWrite.
constexpr std::array<std::string_view, 3> kActiveWriteWords{
    "none", "written", "failed"};

}  // namespace dsp_ports
