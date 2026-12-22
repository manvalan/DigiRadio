// uses-cert: stamp-file GOLD 2F4D-4827-5E79-21FE
/// @file
/// Carries out the scan commands.
#pragma once

#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/scan_runner.hpp"

namespace radio {

/// Does what a scan command says.
// uses-cert: stamp GOLD 9226-F479-5505-878D
class ScanCommands {
public:
    /// The runner must outlive the commands.
    explicit ScanCommands(ScanRunner& scans) noexcept;

    /// Carries out a scan command; any other says which one takes over.
    [[nodiscard]] RadioStatus run(const RadioCommand& command);

private:
    /// Starts the operation.
    [[nodiscard]] RadioStatus apply(const command::StartScan& start);

    /// Stops it.
    [[nodiscard]] RadioStatus apply(const command::CancelScan& cancel);

    /// Gives it a turn.
    [[nodiscard]] RadioStatus apply(const command::AdvanceScan& advance);

    ScanRunner& scans_;
};

/// Whether the command is one of the scan commands.
[[nodiscard]] bool isScanCommand(const RadioCommand& command) noexcept;

}  // namespace radio
