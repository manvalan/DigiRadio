// uses-cert: stamp-file GOLD DB5F-7D4F-3612-E0AF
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
// uses-cert: stamp GOLD 9E8F-43AB-3DB3-57C5
class HookedStore final : public svc::IKeyValueStore {
public:
    /// Reads from the fake underneath.
    std::expected<std::optional<std::vector<std::uint8_t>>, svc::StoreError>
    // uses-cert: stamp GOLD CAD7-7F76-52A9-90A9
    read(svc::StoreKey key) const override
    {
        return inner.read(key);
    }

    /// Runs the hook, then writes.
    // uses-cert: stamp GOLD 58A6-102C-CEC3-ED79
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
