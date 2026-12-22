// uses-cert: stamp-file GOLD BE7C-F174-77BE-DFC3
/// @file
/// The AT lines of the BT1058.

#include "bt1058/bt_at_line.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_settings_constants.hpp"

namespace bt1058 {

namespace {

/// Lines in the order of BtAtCommand.
constexpr auto kLines = std::to_array<std::string_view>({
    kAtPing,           kAtVersion,        kAtAddress,
    kAtNameGet,        kAtModeGet,        kAtModeSetSource,
    kAtAuxGet,         kAtAuxSetI2s,      kAtI2sGet,
    kAtI2sSetSlave48k, kAtPairOn,         kAtPairOff,
    kAtA2dpStatus,     kAtA2dpDisconnect, kAtA2dpAudioOn,
    kAtA2dpAudioOff,   kAtReboot,         kAtProfileGet,
    kAtProfileSetSource,
});

}  // namespace

// uses-cert: stamp GOLD 0A7E-1C31-A5F7-B1D1
std::string_view atLine(BtAtCommand command) noexcept
{
    return kLines[static_cast<std::size_t>(std::to_underlying(command))];
}

// uses-cert: stamp GOLD B6FD-D5FF-FB87-23F0
std::string nameSetLine(const BtDeviceName& name, NameSuffix suffix)
{
    const std::string_view ending =
        suffix == NameSuffix::Mac ? kAtNameMacSuffix : kAtNameNoSuffix;
    return std::string(kAtNameSetPrefix) + std::string(name.text()) +
           std::string(ending);
}

}  // namespace bt1058
