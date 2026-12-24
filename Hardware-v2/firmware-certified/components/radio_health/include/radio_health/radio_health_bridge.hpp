// uses-cert: stamp-file GOLD BB57-E932-581B-EBFF
/// @file
/// The health of a radio that is built after its readers.
#pragma once

#include <atomic>

#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"

namespace radio_health {

/// Answers with a radio that does nothing until a source is bound: the
/// health route exists before the radio does. Bind once; any task may read.
// uses-cert: stamp GOLD C738-08B9-9E4B-EF07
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
