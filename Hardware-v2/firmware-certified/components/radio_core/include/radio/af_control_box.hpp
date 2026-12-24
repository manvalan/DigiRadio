// uses-cert: stamp-file GOLD 2B5F-4476-E9D1-D962
/// @file
/// Settings and counters of following, shared between the radio task and
/// the readers.
#pragma once

#include <expected>
#include <mutex>

#include "radio/af_settings.hpp"
#include "radio/follow_types.hpp"

namespace radio {

/// Every call takes the lock; none touches the radio.
// uses-cert: stamp GOLD 96F9-F288-D616-F5A7
class AfControlBox final : public IFollowLog {
public:
    /// Loads the stored settings; the store must outlive the box.
    explicit AfControlBox(IAfSettingsStore& store);

    /// The settings in force.
    [[nodiscard]] AfSettingsNow settings() const;

    /// The counters as of now.
    [[nodiscard]] AfStats stats() const;

    /// Stores the change, then puts it in force; unchanged when it cannot
    /// be stored.
    [[nodiscard]] std::expected<void, AfStoreError> apply(
        const AfChange& change);

    void note(const FollowEvent& event) override;

private:
    mutable std::mutex mutex_;
    IAfSettingsStore& store_;
    AfSettingsNow settings_{};
    AfStats stats_{};
};

}  // namespace radio
