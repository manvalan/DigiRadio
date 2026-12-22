// uses-cert: stamp-file GOLD CF2F-CD46-40B9-CDFC
/// @file
/// The scan commands.

#include "radio/scan_commands.hpp"

#include <type_traits>
#include <variant>

namespace radio {

// uses-cert: stamp GOLD DBD4-F02E-4734-17AE
ScanCommands::ScanCommands(ScanRunner& scans) noexcept : scans_(scans)
{
}

// uses-cert: stamp GOLD 2691-29E2-7C8C-5902
RadioStatus ScanCommands::run(const RadioCommand& command)
{
    return std::visit(
        [this](const auto& each) -> RadioStatus {
            if constexpr (command::kIsScanCommand<
                              std::decay_t<decltype(each)>>) {
                return apply(each);
            } else {
                return std::unexpected(RadioError::BadArgument);
            }
        },
        command);
}

// uses-cert: stamp GOLD 2B03-B8D0-6D28-C955
RadioStatus ScanCommands::apply(const command::StartScan& start)
{
    return scans_.start(start.request);
}

// uses-cert: stamp GOLD A60C-FDAA-1E6C-38B0
RadioStatus ScanCommands::apply(const command::CancelScan&)
{
    scans_.cancel();
    return {};
}

// uses-cert: stamp GOLD CDDB-10D7-8A47-3624
RadioStatus ScanCommands::apply(const command::AdvanceScan&)
{
    return scans_.advance();
}

// uses-cert: stamp GOLD 7474-89A6-CE9F-60E7
bool isScanCommand(const RadioCommand& command) noexcept
{
    return std::visit(
        [](const auto& each) {
            return command::kIsScanCommand<std::decay_t<decltype(each)>>;
        },
        command);
}

}  // namespace radio
