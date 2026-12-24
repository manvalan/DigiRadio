// uses-cert: stamp-file GOLD CEDA-7F74-4C79-8A99
/// @file
/// The scan commands.

#include "radio/scan_commands.hpp"

#include <type_traits>
#include <variant>

namespace radio {

// uses-cert: stamp GOLD 912D-56C9-232D-0E59
ScanCommands::ScanCommands(ScanRunner& scans) noexcept : scans_(scans)
{
}

// uses-cert: stamp GOLD DC1C-594C-7B4B-09E7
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

// uses-cert: stamp GOLD 598E-6D1E-C008-7D01
RadioStatus ScanCommands::apply(const command::StartScan& start)
{
    return scans_.start(start.request);
}

// uses-cert: stamp GOLD 0169-547E-DF0E-44AB
RadioStatus ScanCommands::apply(const command::CancelScan&)
{
    scans_.cancel();
    return {};
}

// uses-cert: stamp GOLD BA47-5793-8C0B-5455
RadioStatus ScanCommands::apply(const command::AdvanceScan&)
{
    return scans_.advance();
}

// uses-cert: stamp GOLD E523-BF61-19DC-2C4F
bool isScanCommand(const RadioCommand& command) noexcept
{
    return std::visit(
        [](const auto& each) {
            return command::kIsScanCommand<std::decay_t<decltype(each)>>;
        },
        command);
}

}  // namespace radio
