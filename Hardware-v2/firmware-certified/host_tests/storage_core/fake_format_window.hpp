// uses-cert: stamp-file GOLD 0137-CAA7-2C88-6B6D
/// @file
/// Format window set by the test.
#pragma once

#include <atomic>

#include "storage/format_window.hpp"

namespace storage_test {

/// IFormatWindow that answers what the test set: open by default.
// uses-cert: stamp GOLD 3E46-B074-269F-2A58
class FakeFormatWindow final : public storage::IFormatWindow {
public:
    // uses-cert: stamp GOLD 1E5E-BFBB-AB3B-B9CB
    [[nodiscard]] storage::FormatHold now() const noexcept override
    {
        return hold;
    }

    std::atomic<storage::FormatHold> hold{storage::FormatHold::None};
};

}  // namespace storage_test
