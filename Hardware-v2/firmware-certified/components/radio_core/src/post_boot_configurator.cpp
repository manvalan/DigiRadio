// uses-cert: stamp-file GOLD DDE0-2317-9867-E3C9
/// @file
/// Sends the properties of a band to the chip.

#include "radio/post_boot_configurator.hpp"

#include "radio/post_boot_plan.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD 5749-DC0E-3C87-A2D0
PostBootConfigurator::PostBootConfigurator(SiTransport& transport) noexcept
    : transport_(transport)
{
}

// uses-cert: stamp GOLD 73AC-D86D-700D-2FDC
RadioStatus PostBootConfigurator::apply(const RunningApplication& application,
                                        const BootDeadline& deadline)
{
    failed_.reset();
    for (const Property& property :
         PostBootPlan::forBand(application.band())) {
        const RadioStatus sent = send(property, deadline);
        if (!sent) {
            failed_ = property.id();
            return sent;
        }
    }
    return {};
}

// uses-cert: stamp GOLD 25DC-9B2F-F1B7-55D2
std::optional<PropertyId> PostBootConfigurator::failedProperty()
    const noexcept
{
    return failed_;
}

// uses-cert: stamp GOLD F9C1-D5B6-9AE0-645F
RadioStatus PostBootConfigurator::send(const Property& property,
                                       const BootDeadline& deadline)
{
    return transport_.send(setProperty(property)).and_then([&] {
        return deadline.inTime();
    });
}

}  // namespace radio
