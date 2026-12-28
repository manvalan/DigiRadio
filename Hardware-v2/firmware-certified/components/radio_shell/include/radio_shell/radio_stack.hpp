// uses-cert: stamp-file GOLD E6C5-C701-1C6C-CFD9
/// @file
/// The whole radio over the seams of the board.
#pragma once

#include <cstdint>
#include <expected>

#include "api/af_follow.hpp"
#include "api/radio_calibration.hpp"
#include "api/tuner_control.hpp"
#include "boot/boot_error.hpp"
#include "core/monotonic_clock.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_clock_api.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "radio/fm_time_source.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/rds_source.hpp"
#include "radio/radio_service.hpp"
#include "radio/slide_shelf.hpp"
#include "radio_shell/radio_parts_board.hpp"
#include "radio_shell/radio_task.hpp"

namespace radio_shell {

/// Who calls the tuner port, which sets how long a call waits and who its
/// tunes say they come from: the routes tune for a person, the background
/// caller is the resume of the analog side.
enum class TunerCaller : std::uint8_t { Route, Background };

/// The radio from the chip lines to the tuner port. It is large (service,
/// mailbox): keep it static. Building it reads the image store and the
/// crystal records once (the NVS must be initialised, and no other task may
/// be using the bus of the EEPROM); no line and no bus of the chip is
/// touched until a command finds the analog side on.
// uses-cert: stamp GOLD 8782-8931-9105-0A8B
class RadioStack final {
public:
    /// The seams must outlive the stack. The composition owns the shelf of
    /// the slideshow, which the other tasks read; without one there is no
    /// slideshow.
    RadioStack(const RadioBoardSeams& board, const RadioSystemSeams& system,
               radio::SlideShelf* slides = nullptr);

    /// Registers the heartbeat, then creates the radio task.
    /// TaskStartFailed when either step fails.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// The published health, readable from any task.
    [[nodiscard]] const radio::IRadioHealthSource& health() const noexcept;

    /// The published RDS, readable from any task: the health card.
    [[nodiscard]] const radio::IRdsSource& programme() const noexcept;

    /// The time of the FM station, for the clock of the device.
    [[nodiscard]] const radio::IFmTimeSource& fmTime() const noexcept;

    /// The tuner port of the caller: the HTTP layer waits for the outcome
    /// of a call; a task with other work gets Timeout after
    /// radio_api::kBackgroundReplyBudget, and the command ends by itself.
    [[nodiscard]] api::ITunerControl& tuner(
        TunerCaller caller = TunerCaller::Route) noexcept;

    /// The calibration port of the HTTP layer.
    [[nodiscard]] api::IRadioCalibration& calibration() noexcept;

    /// The service following port of the HTTP layer.
    [[nodiscard]] api::IAfFollow& following() noexcept;

    /// The sweeps of the HTTP layer: the scan and spectrum port, and the
    /// ports of the antenna curve and of the crystal job.
    [[nodiscard]] RadioScanFront& sweeps() noexcept;

    /// The signal port and the slide port of the HTTP layer.
    [[nodiscard]] const RadioReaders& readers() const noexcept;

    /// The published scan data, for the health section of the scans.
    [[nodiscard]] const radio::IScanSource& scans() const noexcept;

    /// The loop of the radio task, for start() and for the host tests.
    [[nodiscard]] RadioTask& task() noexcept;

private:
    RadioSystemSeams system_;
    RadioLines lines_;
    RadioPace pace_;
    radio::CrystalSettings crystal_;
    RadioChip chip_;
    radio::RadioService service_;
    RadioFront front_;
};

}  // namespace radio_shell
