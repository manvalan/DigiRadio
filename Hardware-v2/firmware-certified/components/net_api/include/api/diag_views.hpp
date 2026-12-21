// uses-cert: stamp-file GOLD A1DD-EF3A-F9A3-E4BE
/// @file
/// What GET /api/diag reports: the check readings and the figures of the
/// firmware and of the system.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "boot/app_identity.hpp"

namespace api {

/// What happened to one check.
enum class CheckOutcome {
    /// The check did not run: it is reported as skipped, never as passed.
    NotRun,
    /// A reading was taken and it is good.
    MeasuredOk,
    /// A reading was taken, or attempted, and it is bad.
    MeasuredFailed
};

/// The reading of one check.
// uses-cert: stamp GOLD 2660-8687-E39F-C8A4
struct DiagCheck {
    /// Name of the check.
    std::string name;
    /// What happened; NotRun until a reading says otherwise.
    CheckOutcome outcome = CheckOutcome::NotRun;
    /// The reading in words.
    std::string detail;
};

/// Which firmware build is running.
// uses-cert: stamp GOLD 8C7C-7A49-081D-A0E9
struct FirmwareBuild {
    /// Version of the application.
    std::string version;
    /// Version of ESP-IDF.
    std::string idf;
    /// Date and time of the build.
    std::string built;
};

/// The figures of the running firmware.
// uses-cert: stamp GOLD 4C91-DEAC-CB6F-3E86
struct FirmwareRuntime {
    /// Code of the last reset, as ESP-IDF numbers it.
    std::int32_t resetReason;
    /// Seconds since the boot.
    std::uint64_t uptimeSeconds;
    /// Heap free now, in bytes.
    std::uint32_t heapFree;
    /// Lowest free heap since the boot, in bytes.
    std::uint32_t heapMin;
    /// External RAM free now, in bytes.
    std::uint32_t psramFree;
};

/// The "firmware" object of the report.
// uses-cert: stamp GOLD 0C7A-8CD8-6F01-FD97
struct DiagFirmware {
    /// The build.
    FirmwareBuild build;
    /// The figures.
    FirmwareRuntime runtime;
};

/// The boot of the running system.
// uses-cert: stamp GOLD D812-EA85-379D-91F9
struct BootFigures {
    /// Name of the last reset.
    std::string resetReason;
    /// Seconds since the boot.
    std::uint32_t uptimeSeconds;
    /// Label of the running partition.
    std::string partition;
    /// True while the running image is not confirmed yet.
    bool otaPendingVerify;
};

/// The internal heap, in bytes.
// uses-cert: stamp GOLD C1CE-6D80-9276-2453
struct HeapFigures {
    /// Free now.
    std::uint32_t free;
    /// Lowest free since the boot.
    std::uint32_t minFree;
    /// Largest block that can be allocated.
    std::uint32_t largestBlock;
};

/// The images of the radio chip kept by the firmware.
// uses-cert: stamp GOLD CDF0-D80C-EA29-6AA2
struct ImageStoreFigures {
    /// State of the store.
    std::string store;
    /// True when this build links the images in.
    bool embedded;
};

/// The least stack a task ever had free.
// uses-cert: stamp GOLD C2D0-0E74-7B29-1BF0
struct TaskStack {
    /// Name of the task.
    std::string name;
    /// Bytes.
    std::uint32_t minFreeBytes;
};

/// The last values of the fuel gauge and of the charger.
// uses-cert: stamp GOLD B51D-199E-8D4B-5EC2
struct PowerFigures {
    /// True when the values come from a reading.
    bool valid;
    /// Battery voltage in millivolts.
    std::uint32_t millivolts;
    /// Battery charge.
    std::uint32_t percent;
    /// Status register of the charger.
    std::uint32_t chargerStatus;
    /// Fault register of the charger.
    std::uint32_t chargerFault;
};

/// The "system" object of the report.
// uses-cert: stamp GOLD 5F52-F454-28C9-E940
struct DiagSystem {
    /// The boot.
    BootFigures boot;
    /// The heap.
    HeapFigures heap;
    /// The radio images.
    ImageStoreFigures images;
    /// The watched tasks.
    std::vector<TaskStack> stacks;
    /// Battery and charger.
    PowerFigures power;
};

/// Everything one diagnostic run found.
// uses-cert: stamp GOLD EBAD-F62C-4F20-A640
struct DiagReport {
    /// The identifier of the EEPROM; empty when it was not read.
    std::optional<boot::Eui64> eui64;
    /// The firmware figures; empty when they could not be read.
    std::optional<DiagFirmware> firmware;
    /// The system figures; empty when they could not be read.
    std::optional<DiagSystem> system;
    /// The checks, in the order they are reported.
    std::vector<DiagCheck> checks;
};

}  // namespace api
