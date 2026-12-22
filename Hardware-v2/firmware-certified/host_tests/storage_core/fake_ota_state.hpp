// uses-cert: stamp-file GOLD 6040-2EF3-686B-DFC1
/// @file
/// OTA state set by the test.
#pragma once

#include <atomic>

#include "storage/ota_state.hpp"

namespace storage_test {

/// IOtaState that answers what the test set.
// uses-cert: stamp GOLD 744E-CF48-D8E5-C71D
class FakeOtaState final : public storage::IOtaState {
public:
    // uses-cert: stamp GOLD 6F57-45D3-2D6D-D5C2
    [[nodiscard]] storage::OtaActivity activity() const override
    {
        return running ? storage::OtaActivity::Running
                       : storage::OtaActivity::Idle;
    }

    std::atomic<bool> running{false};
};

}  // namespace storage_test
