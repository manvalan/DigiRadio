// uses-cert: stamp-file GOLD BEBB-0B6B-3FDE-3965
/// @file
/// What a RadioService is given.
#pragma once

#include "radio/alive.hpp"
#include "radio/analog_window.hpp"
#include "radio/boot_loader.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/chosen_images.hpp"
#include "radio/property_writes.hpp"
#include "radio/scan_box.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"
#include "radio/tune_injection.hpp"
#include "radio/xtal_stores.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// What the calibration of the crystal needs. All must outlive the
/// service.
// uses-cert: stamp GOLD 7B91-06BE-9D5A-26A0
struct CalibrationParts {
    /// The crystal values in use; the loader boots with them.
    CrystalSettings& settings;
    /// Where a calibration is stored.
    IXtalStore& store;
    /// Pauses of a measure; they must show the task is alive.
    IDelay& delay;
};

/// What the scans need. All must outlive the service.
// uses-cert: stamp GOLD 2369-94C1-FAB5-DFC8
struct ScanParts {
    /// The published scan data.
    ScanBox& box;
    /// Time of the job budgets.
    const core::IMonotonicClock& clock;
};

/// What the long operations need.
// uses-cert: stamp GOLD E98E-2619-C8A3-8CBA
struct OperationParts {
    /// The calibration.
    CalibrationParts calibration;
    /// The scans.
    ScanParts scan;
    /// The writes of the trial image; none in the release.
    IPropertyWrites* writes = nullptr;
};

/// The ways to the chip. Only the task that runs the service may use them.
// uses-cert: stamp GOLD EECD-3C12-0ED1-7D5D
struct ChipParts {
    /// Boot of the chip.
    BootLoader& loader;
    /// Commands to the chip.
    SiTransport& transport;
    /// Wait for the end of a tune.
    StcWaiter& stc;
};

/// Collaborators of the service. All must outlive it. The chip parts come
/// first, so that a list of seven references still fills them.
// uses-cert: stamp GOLD D78C-6C1A-7539-6005
struct RadioParts {
    /// Loader, transport and STC waiter.
    ChipParts chip;
    /// The copies of the images, chosen before every boot.
    ChosenImages& images;
    /// The power-on of the analog section; the loader and the transport
    /// reach the chip through gates on this same window.
    AnalogWindow& window;
    /// Watchdog of the task.
    IAlive& alive;
    /// The long operations.
    OperationParts operations;
    /// Injection of the DAB tunes; none in the release (Automatic).
    const ITuneInjection* injection = nullptr;
};

}  // namespace radio
