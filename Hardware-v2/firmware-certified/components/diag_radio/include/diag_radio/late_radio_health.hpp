// uses-cert: stamp-file GOLD C12F-8AFF-792C-B69E
/// @file
/// The health of a radio that the start may or may not build.
#pragma once

#include <atomic>
#include <optional>

#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"

namespace diag {

/// Tells apart a radio that was never built from one that reports nothing.
/// Bind once; any task may read.
// uses-cert: stamp GOLD 1DC2-3E8A-E3F1-FF54
class LateRadioHealth final {
public:
    /// Reads this source from now on; it must outlive this object.
    void bind(const radio::IRadioHealthSource& source) noexcept;

    /// The health of the bound source; empty without one.
    [[nodiscard]] std::optional<radio::RadioHealth> health() const;

private:
    std::atomic<const radio::IRadioHealthSource*> source_{nullptr};
};

}  // namespace diag
