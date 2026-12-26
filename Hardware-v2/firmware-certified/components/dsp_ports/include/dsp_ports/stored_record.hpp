// uses-cert: stamp-file GOLD 96BD-1CDF-DBBE-FFA4
/// @file
/// What the store holds under the key of a sound record, and whether it may
/// be written over. Pure but for the read.
#pragma once

#include <cstdint>
#include <optional>

#include "dsp/record_frame.hpp"
#include "svc/key_value_store.hpp"

namespace dsp_ports {

/// What a key holds, as health can show it.
enum class StoredCondition : std::uint8_t {
    /// Not looked at yet.
    Unread,
    /// Nothing is saved.
    Empty,
    /// A whole record.
    Saved,
    /// Bytes that are no record; the next save replaces them.
    Corrupt,
    /// A record of a newer firmware; never written over.
    NewerVersion,
    /// The store could not read it; it may be anything.
    ReadFailed,
};

/// Whether what is there may be replaced.
// uses-cert: stamp GOLD 4CF0-8825-9FA2-F983
[[nodiscard]] constexpr bool mayBeWrittenOver(
    StoredCondition condition) noexcept
{
    return condition == StoredCondition::Empty ||
           condition == StoredCondition::Saved ||
           condition == StoredCondition::Corrupt;
}

/// The condition of a key and the value it holds, if any.
// uses-cert: stamp GOLD 81AC-0F1B-A867-FA51
template <typename Value>
struct Found {
    /// What is there.
    StoredCondition condition;
    /// The value, only when saved.
    std::optional<Value> value;
};

/// What a failed read means: a value too long for the store never becomes
/// readable by trying again.
// uses-cert: stamp GOLD B4E4-F3BC-4A54-2A55
[[nodiscard]] constexpr StoredCondition conditionOf(
    svc::StoreError error) noexcept
{
    return error == svc::StoreError::TooLarge ? StoredCondition::Corrupt
                                              : StoredCondition::ReadFailed;
}

/// Reads the record under the key. Decode gives the value, nothing for a
/// cleared record, or the error of the record.
template <typename Value, typename Decode>
// uses-cert: stamp GOLD 40A3-921B-B2D8-CABD
[[nodiscard]] Found<Value> readRecord(const svc::IKeyValueStore& store,
                                      svc::StoreKey key, Decode decode)
{
    const auto bytes = store.read(key);
    if (!bytes) {
        return {conditionOf(bytes.error()), std::nullopt};
    }
    if (!bytes->has_value()) {
        return {StoredCondition::Empty, std::nullopt};
    }
    const auto decoded = decode(**bytes);
    if (!decoded) {
        return {decoded.error() == dsp::RecordError::NewerVersion
                    ? StoredCondition::NewerVersion
                    : StoredCondition::Corrupt,
                std::nullopt};
    }
    const std::optional<Value> value = *decoded;
    return {value ? StoredCondition::Saved : StoredCondition::Empty, value};
}

}  // namespace dsp_ports
