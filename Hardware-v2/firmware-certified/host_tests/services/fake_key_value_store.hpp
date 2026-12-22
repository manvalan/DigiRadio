// uses-cert: stamp-file GOLD 4A21-4559-1998-3B15
/// @file
/// Key-value store in RAM that counts its calls and can be told to fail.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "svc/key_value_store.hpp"

namespace station_test {

/// What the fake holds and what happened to it.
// uses-cert: stamp GOLD 3CC9-D1BC-F9B0-973F
struct FakeStoreState {
    std::map<svc::StoreKey, std::vector<std::uint8_t>> values;
    std::size_t reads{0};
    std::size_t writes{0};
    std::optional<svc::StoreError> readFailure;
    std::optional<svc::StoreError> writeFailure;
};

/// Stands for the NVS adapter; a failed write keeps the old value.
// uses-cert: stamp GOLD 8CD6-2F1C-80B1-0A84
class FakeKeyValueStore final : public svc::IKeyValueStore {
public:
    /// The content and the counters, open to the test.
    // uses-cert: stamp GOLD B68F-196E-83B1-AD1E
    [[nodiscard]] FakeStoreState& state() const noexcept { return state_; }

    /// Counts the call and answers from the map.
    std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
    // uses-cert: stamp GOLD 2B14-D2C5-0E50-D300
    read(svc::StoreKey key) const override
    {
        ++state_.reads;
        if (state_.readFailure) {
            return std::unexpected(*state_.readFailure);
        }
        if (!state_.values.contains(key)) {
            return std::nullopt;
        }
        return state_.values.at(key);
    }

    /// Counts the call and keeps the bytes unless told to fail.
    // uses-cert: stamp GOLD 436C-60A9-22D2-6F40
    std::expected<void, svc::StoreError> write(
        svc::StoreKey key, std::span<const std::uint8_t> bytes) override
    {
        ++state_.writes;
        if (state_.writeFailure) {
            return std::unexpected(*state_.writeFailure);
        }
        state_.values[key].assign(bytes.begin(), bytes.end());
        return {};
    }

private:
    mutable FakeStoreState state_;
};

}  // namespace station_test
