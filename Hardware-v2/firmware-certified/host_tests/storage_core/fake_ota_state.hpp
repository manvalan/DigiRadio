// uses-cert: stamp-file GOLD 2B62-B8DE-07BA-EB14
/// @file
/// OTA state set by the test.
#pragma once

#include <atomic>

#include "storage/ota_state.hpp"

namespace storage_test {

/// IOtaState that answers what the test set.
// uses-cert: stamp GOLD 760A-E1CF-E09E-B909
class FakeOtaState final : public storage::IOtaState {
public:
    // uses-cert: stamp GOLD 3516-F25A-821F-1CC9
    [[nodiscard]] storage::OtaActivity activity() const override
    {
        return running ? storage::OtaActivity::Running
                       : storage::OtaActivity::Idle;
    }

    std::atomic<bool> running{false};
};

}  // namespace storage_test
