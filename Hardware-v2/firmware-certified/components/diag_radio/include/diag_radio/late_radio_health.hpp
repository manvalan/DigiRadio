// uses-cert: stamp-file GOLD 2811-3F98-2406-B013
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
// uses-cert: stamp GOLD 2399-30E9-6FB4-5FC9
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
