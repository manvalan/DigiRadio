// uses-cert: stamp-file GOLD 35B9-3174-9461-6167
/// @file
/// Construction and start of the USB side.
#include "usb_side.hpp"

#include "composition/idf_running_image.hpp"
#include "usb/usb_words.hpp"
#include "usb_shell/chip_revision.hpp"

namespace firmware {

// uses-cert: stamp GOLD 8337-7F71-AAB1-2868
UsbSerialSide::UsbSerialSide(const boot::IOtaState& busy,
                             const core::IMonotonicClock& clock)
    : gate(busy),
      hello(usb::helloOf(composition::readRunningImage().version,
                         usb_shell::chipRevision())),
      session({gate, asked, out, hello}),
      binding{session, clock}
{
}

// uses-cert: stamp GOLD 781B-0619-45A5-D099
UsbLinkSide::UsbLinkSide(const usb_shell::CdcBinding& binding,
                         boot::IDelay& delay) noexcept
    : link(binding), keeper(link, delay), guard(keeper)
{
}

// uses-cert: stamp GOLD F3DF-9AA8-78AC-C069
UsbDownloadSide::UsbDownloadSide(boot::IRestartQuiet& quiet,
                                 usb::LinkKeeper& keeper) noexcept
    : sequence({quiet, keeper, rom})
{
}

// uses-cert: stamp GOLD AFF1-B576-7218-247B
UsbSide::UsbSide(const UsbSideParts& parts, boot_shell::IEspTaskApi& tasks,
                 const boot::IRunCondition& run)
    : serial(parts.busy, parts.clock),
      link(serial.binding, parts.delay),
      download(parts.quiet, link.keeper),
      upkeep({parts.power, link.keeper, serial.session, parts.health,
              usb_shell::chipRevision()},
             {serial.asked, download.sequence}),
      task(tasks, {upkeep, parts.clock, parts.delay, run})
{
}

/// A guard that could not be armed leaves the USB off: a restart would
/// leave a ghost device on the host.
// uses-cert: stamp GOLD 00EE-86C1-2E89-2D90
void UsbSide::start()
{
    if (link.guard.arm()) {
        static_cast<void>(task.start());
    }
}

}  // namespace firmware
