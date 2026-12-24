// uses-cert: stamp-file GOLD 5146-260A-9280-3B27
/// @file
/// Sends the properties of a band to the chip.

#include "radio/post_boot_configurator.hpp"

#include "radio/post_boot_plan.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD 694A-3386-FE7C-8139
PostBootConfigurator::PostBootConfigurator(SiTransport& transport) noexcept
    : transport_(transport)
{
}

// uses-cert: stamp GOLD 8A2A-FF1E-6EC7-A285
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

// uses-cert: stamp GOLD 2190-3474-E8F2-3875
std::optional<PropertyId> PostBootConfigurator::failedProperty()
    const noexcept
{
    return failed_;
}

// uses-cert: stamp GOLD 0BD0-3DCF-7BB9-4AF3
RadioStatus PostBootConfigurator::send(const Property& property,
                                       const BootDeadline& deadline)
{
    return transport_.send(setProperty(property)).and_then([&] {
        return deadline.inTime();
    });
}

}  // namespace radio
