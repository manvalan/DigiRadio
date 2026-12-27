// uses-cert: stamp-file GOLD 348E-48B5-4473-D9CD
/// @file
/// The wait of a scan for the whole service list of an ensemble.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "radio/dab_service_list.hpp"
#include "radio/list_wait.hpp"

namespace radio {

/// The services of a list in short: two lists with other services have
/// other signs (the sum of the ids may wrap, which a sweep never meets).
// uses-cert: stamp GOLD EC11-2F58-9A68-7196
struct ListSign {
    /// Services of the list.
    std::size_t count{0};
    /// Sum of their identifiers.
    std::uint64_t idSum{0};

    /// Same services.
    [[nodiscard]] bool operator==(const ListSign&) const noexcept = default;
};

/// Remembers the last list seen on a channel and since when it is the
/// same. A list is taken once it stays the same for kServiceListSettle,
/// or, at kServiceListWait from the tune, as the chip last gave it.
// uses-cert: stamp GOLD ED89-21E6-5DE0-AF7A
class ServiceListSettle {
public:
    /// The wait of a channel tuned at start.
    explicit ServiceListSettle(core::Instant<core::ms> start) noexcept;

    /// Takes the list the chip holds now (none yet: nullopt).
    void note(const std::optional<ServiceList>& list,
              core::Instant<core::ms> now) noexcept;

    /// Whether to wait for more, at now.
    [[nodiscard]] ListWait verdict(core::Instant<core::ms> now) const noexcept;

private:
    core::Instant<core::ms> start_;
    core::Instant<core::ms> since_;
    ListSign sign_{};
};

}  // namespace radio
