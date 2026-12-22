// uses-cert: stamp-file GOLD AE55-39AE-CD0A-7A4F
/// @file
/// Key-value store that also writes down which keys were read, in order.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

#include "services/fake_key_value_store.hpp"

namespace compose_test {

/// The fake store, with the order of the reads and a read that fails on one
/// key only.
// uses-cert: stamp GOLD 8611-3782-1CB5-D1E7
class RecordingStore final : public svc::IKeyValueStore {
public:
    /// Writes the key down and answers from the fake.
    std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
    // uses-cert: stamp GOLD 4CB9-6578-EC4F-6B27
    read(const char* key) const override
    {
        keys_.emplace_back(key);
        if (broken.contains(key)) {
            return std::unexpected(svc::StoreError::ReadFailed);
        }
        return values.read(key);
    }

    /// Keeps the bytes in the fake.
    // uses-cert: stamp GOLD 4949-127E-D09E-7732
    std::expected<void, svc::StoreError> write(
        const char* key, std::span<const std::uint8_t> bytes) override
    {
        return values.write(key, bytes);
    }

    /// The keys read, first to last.
    // uses-cert: stamp GOLD D69D-3E53-AA79-9926
    [[nodiscard]] const std::vector<std::string>& keys() const
    {
        return keys_;
    }

    /// The values and the counters.
    station_test::FakeKeyValueStore values;
    /// Keys whose read fails.
    std::set<std::string> broken;

private:
    mutable std::vector<std::string> keys_;
};

}  // namespace compose_test
