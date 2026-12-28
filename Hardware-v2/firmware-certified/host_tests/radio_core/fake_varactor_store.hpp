// uses-cert: stamp-file GOLD DE16-90EE-F3DE-5CC3
/// @file
/// The NVS record of the varactor line, in memory.
#pragma once

#include <optional>

#include "radio/varactor_line.hpp"

namespace radio_test {

/// What a test puts in the record and what the code writes there.
// uses-cert: stamp GOLD 722D-ECC9-1CD3-5BA3
class FakeVaractorStore final : public radio::IVaractorStore {
public:
    /// What the next read returns.
    radio::VaractorRead held{radio::RecordState::Absent};
    /// The line of the last save.
    std::optional<radio::VaractorLine> saved;
    /// Saves and erases fail from now on.
    bool broken = false;

    /// See the interface.
    // uses-cert: stamp GOLD 9D0E-1450-64E0-95C1
    [[nodiscard]] radio::VaractorRead read() const noexcept override
    {
        return held;
    }

    /// See the interface.
    // uses-cert: stamp GOLD 9CBF-A53E-7566-57F6
    [[nodiscard]] std::expected<void, radio::VaractorStoreError> save(
        const radio::VaractorLine& line) noexcept override
    {
        if (broken) {
            return std::unexpected(radio::VaractorStoreError::SaveFailed);
        }
        saved = line;
        held = {radio::RecordState::Valid, line};
        return {};
    }

    /// See the interface.
    [[nodiscard]] std::expected<void, radio::VaractorStoreError>
    // uses-cert: stamp GOLD 275D-D97C-970A-3E2C
    erase() noexcept override
    {
        if (broken) {
            return std::unexpected(radio::VaractorStoreError::EraseFailed);
        }
        held = {radio::RecordState::Absent};
        return {};
    }
};

}  // namespace radio_test
