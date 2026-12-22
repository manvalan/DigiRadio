// uses-cert: stamp-file GOLD 75ED-6303-82ED-63BC
/// @file
/// A fake store that lets the test act while a value is being written.
#pragma once

#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <vector>

#include "fake_key_value_store.hpp"
#include "svc/key_value_store.hpp"

namespace svc_test {

/// The fake store, with a hook run inside each write.
// uses-cert: stamp GOLD 0AF0-FC85-CB5F-778F
class HookedStore final : public svc::IKeyValueStore {
public:
    /// Reads from the fake underneath.
    std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
    // uses-cert: stamp GOLD B40E-63BE-D628-FDB4
    read(svc::StoreKey key) const override
    {
        return inner.read(key);
    }

    /// Runs the hook, then writes.
    // uses-cert: stamp GOLD F6EA-A6B3-9B01-9EA5
    std::expected<void, svc::StoreError> write(
        svc::StoreKey key, std::span<const std::uint8_t> bytes) override
    {
        if (during) {
            during();
        }
        return inner.write(key, bytes);
    }

    station_test::FakeKeyValueStore inner;
    std::function<void()> during;
};

}  // namespace svc_test
