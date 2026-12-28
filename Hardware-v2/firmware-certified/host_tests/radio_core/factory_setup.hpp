// uses-cert: stamp-file GOLD 2574-2A57-DB19-E0CD
/// @file
/// The post-boot configurator of the rigs: the DAB front end of the
/// factory, as before any curve.
#pragma once

#include <optional>

#include "radio/post_boot_configurator.hpp"
#include "radio/varactor_line.hpp"

namespace radio_test {

/// A PostBootConfigurator over the transport and the factory line.
// uses-cert: stamp GOLD 8431-BE28-FF9E-32E4
class FactorySetup final : public radio::IPostBootSetup {
public:
    /// The transport must outlive the setup.
    // uses-cert: stamp GOLD 1F30-D645-2A90-9666
    explicit FactorySetup(radio::SiTransport& transport) noexcept
        : setup_(transport, line_)
    {
    }

    /// See the interface.
    // uses-cert: stamp GOLD CC1C-B73A-7C69-DE1A
    [[nodiscard]] radio::RadioStatus apply(
        const radio::RunningApplication& application,
        const radio::BootDeadline& deadline) override
    {
        return setup_.apply(application, deadline);
    }

    /// See the interface.
    // uses-cert: stamp GOLD 4649-C61C-290B-75DE
    [[nodiscard]] std::optional<radio::PropertyId> failedProperty()
        const noexcept override
    {
        return setup_.failedProperty();
    }

private:
    radio::ConstantVaractor line_{radio::VaractorLine::factory()};
    radio::PostBootConfigurator setup_;
};

}  // namespace radio_test
