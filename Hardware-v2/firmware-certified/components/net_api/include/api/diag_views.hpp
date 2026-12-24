// uses-cert: stamp-file GOLD 9BA9-1DE5-DC47-B56D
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
// uses-cert: stamp GOLD 10AF-FF5C-1604-FC15
struct DiagCheck {
    /// Name of the check.
    std::string name;
    /// What happened; NotRun until a reading says otherwise.
    CheckOutcome outcome = CheckOutcome::NotRun;
    /// The reading in words.
    std::string detail;
};

/// Which firmware build is running.
// uses-cert: stamp GOLD 3428-29C9-D745-3CE2
struct FirmwareBuild {
    /// Version of the application.
    std::string version;
    /// Version of ESP-IDF.
    std::string idf;
    /// Date and time of the build.
    std::string built;
};

/// The figures of the running firmware.
// uses-cert: stamp GOLD 9D4F-0E02-AED6-E3B3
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
// uses-cert: stamp GOLD 259B-594D-36B8-10D7
struct DiagFirmware {
    /// The build.
    FirmwareBuild build;
    /// The figures.
    FirmwareRuntime runtime;
};

/// The boot of the running system.
// uses-cert: stamp GOLD FE92-9864-6920-8343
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
// uses-cert: stamp GOLD 723C-944C-4599-CFBC
struct HeapFigures {
    /// Free now.
    std::uint32_t free;
    /// Lowest free since the boot.
    std::uint32_t minFree;
    /// Largest block that can be allocated.
    std::uint32_t largestBlock;
};

/// The images of the radio chip kept by the firmware.
// uses-cert: stamp GOLD 4DD5-F1A1-7660-7BF8
struct ImageStoreFigures {
    /// State of the store.
    std::string store;
    /// True when this build links the images in.
    bool embedded;
};

/// The least stack a task ever had free.
// uses-cert: stamp GOLD FEE9-E008-D5F6-9345
struct TaskStack {
    /// Name of the task.
    std::string name;
    /// Bytes.
    std::uint32_t minFreeBytes;
};

/// The last values of the fuel gauge and of the charger.
// uses-cert: stamp GOLD 7EA5-A364-5213-1E60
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
// uses-cert: stamp GOLD 5853-E688-44C4-8A6E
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
// uses-cert: stamp GOLD 8A3B-7749-74E0-4A9B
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
