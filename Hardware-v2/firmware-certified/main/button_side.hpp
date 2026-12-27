// uses-cert: stamp-file GOLD A605-D901-0E70-820D
/// @file
/// The BOOT button after the boot: its interrupt, the toggle and the step of
/// the services loop.
#pragma once

#include "boot_shell/idf_button_edges.hpp"
#include "boot_shell/idf_gpio_isr_api.hpp"
#include "button/button_job.hpp"
#include "button/power_toggle.hpp"
#include "composition/standby_wake.hpp"

namespace firmware {

/// What the button side is built over. All of it outlives the side.
// uses-cert: stamp GOLD 3D16-BB65-8920-7342
struct ButtonSources {
    /// The start of a listening command.
    api::IListenStart& start;
    /// The stop of a person.
    api::IListenStop& stop;
    /// The analog domain, only asked.
    const power::IAnalogControl& analog;
    /// Whether the flash is busy.
    const boot::IOtaState& update;
    /// Where the listening stands, only asked.
    const power::IListeningView& listening;
    /// The standby every actor uses.
    compose::StandbyLedger& standby;
};

/// The button over the stop and the start of a person. Building it touches
/// nothing; the job arms only after ButtonJob::start.
// uses-cert: stamp GOLD 19D2-4D0B-DE87-9DB3
struct ButtonSide {
    /// Builds it over what a touch acts through, which must outlive it.
    // uses-cert: stamp GOLD 1E38-8CAC-75E2-ABC2
    explicit ButtonSide(const ButtonSources& sources) noexcept
        : wake{sources.standby},
          toggle{{sources.start, sources.stop, sources.analog, sources.update,
                  sources.listening, wake}}
    {
    }

    /// The edge interrupt of ESP-IDF.
    boot_shell::IdfGpioIsrApi isr{};
    /// Its edges.
    boot_shell::IdfButtonEdges edges{isr};
    /// The standby of the app, for a touch.
    composition::StandbyWake wake;
    /// What a touch does.
    button::PowerToggle toggle;
    /// The step of the loop.
    button::ButtonJob job{{edges, toggle}};
};

}  // namespace firmware
