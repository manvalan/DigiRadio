// uses-cert: stamp-file GOLD 4123-5A4B-500D-FC96
/// @file
/// The BOOT button after the boot: its interrupt, the toggle and the step of
/// the services loop.
#pragma once

#include "boot_shell/idf_button_edges.hpp"
#include "boot_shell/idf_gpio_isr_api.hpp"
#include "button/button_job.hpp"
#include "button/power_toggle.hpp"

namespace firmware {

/// The button over the stop and the start of a person. Building it touches
/// nothing; the job arms only after ButtonJob::start.
// uses-cert: stamp GOLD 674F-EE64-DD8A-907D
struct ButtonSide {
    /// Builds it over what a touch acts through, which must outlive it.
    // uses-cert: stamp GOLD E177-02DF-8255-29F9
    explicit ButtonSide(const button::TogglePorts& ports) noexcept
        : toggle{ports}
    {
    }

    /// The edge interrupt of ESP-IDF.
    boot_shell::IdfGpioIsrApi isr{};
    /// Its edges.
    boot_shell::IdfButtonEdges edges{isr};
    /// What a touch does.
    button::PowerToggle toggle;
    /// The step of the loop.
    button::ButtonJob job{edges, toggle};
};

}  // namespace firmware
