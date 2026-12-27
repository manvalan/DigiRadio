// uses-cert: stamp-file GOLD 6CD5-E48C-3BB0-B153
/// @file
/// Sends the properties of a band to the chip.

#include "radio/post_boot_configurator.hpp"

#include "radio/post_boot_plan.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD 976D-5FEF-6AA1-C827
PostBootConfigurator::PostBootConfigurator(SiTransport& transport) noexcept
    : transport_(transport)
{
}

// uses-cert: stamp GOLD 09F2-A396-BC3F-D2C3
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
    return sendWrites(application.band(), deadline);
}

// uses-cert: stamp GOLD DC33-FFF1-BB49-E86A
void PostBootConfigurator::addAfterPlan(const IPropertyWrites* writes) noexcept
{
    writes_ = writes;
}

// uses-cert: stamp GOLD 2C8E-A2AD-8FBC-361B
RadioStatus PostBootConfigurator::sendWrites(Band band,
                                             const BootDeadline& deadline)
{
    const std::size_t count = writes_ == nullptr ? 0 : writes_->count(band);
    RadioStatus sent{};
    for (std::size_t index = 0; sent && index < count; ++index) {
        sent = sendKept(writes_->at(band, index), deadline);
    }
    return sent;
}

// uses-cert: stamp GOLD 8AFB-4941-7224-0FCE
RadioStatus PostBootConfigurator::sendKept(const Property& property,
                                           const BootDeadline& deadline)
{
    const RadioStatus sent = send(property, deadline);
    if (!sent) {
        failed_ = property.id();
    }
    return sent;
}

// uses-cert: stamp GOLD 70D2-FA4B-D2AB-0F0A
std::optional<PropertyId> PostBootConfigurator::failedProperty()
    const noexcept
{
    return failed_;
}

// uses-cert: stamp GOLD B32A-4569-0FB6-801C
RadioStatus PostBootConfigurator::send(const Property& property,
                                       const BootDeadline& deadline)
{
    return transport_.send(setProperty(property)).and_then([&] {
        return deadline.inTime();
    });
}

}  // namespace radio
