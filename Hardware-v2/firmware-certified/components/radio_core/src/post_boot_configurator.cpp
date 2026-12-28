// uses-cert: stamp-file GOLD 6852-6B2B-943F-0707
/// @file
/// Sends the properties of a band to the chip.

#include "radio/post_boot_configurator.hpp"

#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD E372-A315-28C7-8B08
PostBootConfigurator::PostBootConfigurator(
    SiTransport& transport, const IVaractorSource& dab) noexcept
    : transport_(transport), dab_(dab)
{
}

// uses-cert: stamp GOLD E28C-7F17-3459-B711
RadioStatus PostBootConfigurator::apply(const RunningApplication& application,
                                        const BootDeadline& deadline)
{
    failed_.reset();
    // Read once: both codes of the front end come from the same line.
    return sendAll(application.band(), dab_.dabLine(), deadline);
}

// uses-cert: stamp GOLD 83E9-34F4-77F4-6429
RadioStatus PostBootConfigurator::sendAll(Band band, const VaractorLine& dab,
                                          const BootDeadline& deadline)
{
    for (const Property& property : PostBootPlan::forBand(band)) {
        const RadioStatus sent =
            send(PostBootPlan::sent(band, property, dab), deadline);
        if (!sent) {
            failed_ = property.id();
            return sent;
        }
    }
    return {};
}

// uses-cert: stamp GOLD B635-DD77-62F8-1F4D
std::optional<PropertyId> PostBootConfigurator::failedProperty()
    const noexcept
{
    return failed_;
}

// uses-cert: stamp GOLD CA6E-29A6-709B-F8D3
RadioStatus PostBootConfigurator::send(const Property& property,
                                       const BootDeadline& deadline)
{
    return transport_.send(setProperty(property)).and_then([&] {
        return deadline.inTime();
    });
}

}  // namespace radio
