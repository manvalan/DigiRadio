// uses-cert: stamp-file GOLD 99C4-F1DE-5F1F-1C9C
/// @file
/// Carries out the property commands of the trial image on the radio task.
#pragma once

#include <optional>

#include "radio/property_address.hpp"
#include "radio/property_command.hpp"
#include "radio/property_writes.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_hardware.hpp"

namespace radio {

/// Reads and writes single properties of the running application. Without
/// writes to keep, as in the release, it refuses every write.
// uses-cert: stamp GOLD 9765-AEB6-666B-04DB
class PropertyDesk {
public:
    /// The hardware and the writes, which may be none, must outlive the
    /// desk.
    PropertyDesk(RadioHardware& radio, IPropertyWrites* writes) noexcept;

    /// Carries out one command. NotBooted when no application runs,
    /// BadArgument when a write cannot be kept, the error of the chip when
    /// it refuses the command.
    [[nodiscard]] RadioStatus run(const command::ChipProperty& request);

    /// What the last command answered; empty after a failure of the chip.
    [[nodiscard]] std::optional<ChipAnswer> answer() const noexcept;

private:
    [[nodiscard]] RadioStatus apply(const command::ReadProperty& read);
    [[nodiscard]] RadioStatus apply(const command::WriteProperty& write);
    [[nodiscard]] RadioStatus apply(const command::ReadTestRssi& read);
    [[nodiscard]] RadioStatus apply(const command::ForgetWrites& forget);

    /// Writes and keeps the property in the band that runs.
    [[nodiscard]] RadioStatus keep(Band band,
                                   const command::WriteProperty& write);

    /// The band of the application that runs; NotBooted when none does.
    [[nodiscard]] RadioResult<Band> runningBand() const noexcept;

    /// The link of the application that runs; NotBooted when none does.
    [[nodiscard]] RadioResult<TunerLink*> runningLink() const noexcept;

    RadioHardware& radio_;
    IPropertyWrites* writes_;
    std::optional<ChipAnswer> answer_;
};

}  // namespace radio
