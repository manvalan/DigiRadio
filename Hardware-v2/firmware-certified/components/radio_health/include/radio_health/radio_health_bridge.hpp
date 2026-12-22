// uses-cert: stamp-file GOLD 241E-25A2-CF94-A0C0
/// @file
/// The health of a radio that is built after its readers.
#pragma once

#include <atomic>

#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"

namespace radio_health {

/// Answers with a radio that does nothing until a source is bound: the
/// health route exists before the radio does. Bind once; any task may read.
// uses-cert: stamp GOLD C90F-EE8E-C792-6D66
class RadioHealthBridge final : public radio::IRadioHealthSource {
public:
    /// Reads this source from now on; it must outlive the bridge.
    void bind(const radio::IRadioHealthSource& source) noexcept;

    /// The health of the bound source, or an empty one.
    [[nodiscard]] radio::RadioHealth health() const override;

private:
    std::atomic<const radio::IRadioHealthSource*> source_{nullptr};
};

}  // namespace radio_health
