// uses-cert: stamp-file GOLD 8946-BD7C-E8BC-0DB2
/// @file
/// What a RadioService is given.
#pragma once

#include "radio/alive.hpp"
#include "radio/analog_window.hpp"
#include "radio/boot_loader.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/chosen_images.hpp"
#include "radio/scan_box.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"
#include "radio/xtal_stores.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// What the calibration of the crystal needs. All must outlive the
/// service.
// uses-cert: stamp GOLD 945E-6331-0AFC-CF4E
struct CalibrationParts {
    /// The crystal values in use; the loader boots with them.
    CrystalSettings& settings;
    /// Where a calibration is stored.
    IXtalStore& store;
    /// Pauses of a measure; they must show the task is alive.
    IDelay& delay;
};

/// What the scans need. All must outlive the service.
// uses-cert: stamp GOLD E21A-8573-0AE1-19A5
struct ScanParts {
    /// The published scan data.
    ScanBox& box;
    /// Time of the job budgets.
    const core::IMonotonicClock& clock;
};

/// What the long operations need.
// uses-cert: stamp GOLD 1A06-33A7-1103-8CB1
struct OperationParts {
    /// The calibration.
    CalibrationParts calibration;
    /// The scans.
    ScanParts scan;
};

/// Collaborators of the service. All must outlive it. Only the task that
/// runs the service may use the loader, the transport and the waiter.
// uses-cert: stamp GOLD 2B5E-B67A-A548-BC5C
struct RadioParts {
    /// Boot of the chip.
    BootLoader& loader;
    /// Commands to the chip.
    SiTransport& transport;
    /// Wait for the end of a tune.
    StcWaiter& stc;
    /// The copies of the images, chosen before every boot.
    ChosenImages& images;
    /// The power-on of the analog section; the loader and the transport
    /// reach the chip through gates on this same window.
    AnalogWindow& window;
    /// Watchdog of the task.
    IAlive& alive;
    /// The long operations.
    OperationParts operations;
};

}  // namespace radio
