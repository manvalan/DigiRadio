// uses-cert: stamp-file GOLD 2C69-B5FD-45DA-6C97
/// @file
/// Key-value store that also writes down which keys were read, in order.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <set>
#include <span>
#include <vector>

#include "services/fake_key_value_store.hpp"

namespace compose_test {

/// The fake store, with the order of the reads and a read that fails on one
/// key only.
// uses-cert: stamp GOLD FB54-91B4-4933-D04C
class RecordingStore final : public svc::IKeyValueStore {
public:
    /// Writes the key down and answers from the fake.
    std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
    // uses-cert: stamp GOLD F5ED-C375-A66E-B2DF
    read(svc::StoreKey key) const override
    {
        keys_.emplace_back(key);
        if (broken.contains(key)) {
            return std::unexpected(svc::StoreError::ReadFailed);
        }
        return values.read(key);
    }

    /// Keeps the bytes in the fake.
    // uses-cert: stamp GOLD 7C40-3B93-30AC-3FA5
    std::expected<void, svc::StoreError> write(
        svc::StoreKey key, std::span<const std::uint8_t> bytes) override
    {
        return values.write(key, bytes);
    }

    /// The keys read, first to last.
    // uses-cert: stamp GOLD 698D-9E13-8A92-3594
    [[nodiscard]] const std::vector<svc::StoreKey>& keys() const
    {
        return keys_;
    }

    /// The values and the counters.
    station_test::FakeKeyValueStore values;
    /// Keys whose read fails.
    std::set<svc::StoreKey> broken;

private:
    mutable std::vector<svc::StoreKey> keys_;
};

}  // namespace compose_test
