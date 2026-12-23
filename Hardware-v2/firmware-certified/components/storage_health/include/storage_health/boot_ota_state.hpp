// uses-cert: stamp-file GOLD A3A4-0C5C-EDCB-7823
/// @file
/// The update flag of the boot path as the filesystem asks for it.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "storage/ota_state.hpp"

namespace storage_health {

/// storage::IOtaState over boot::IOtaState.
// uses-cert: stamp GOLD A721-57A7-B1B6-1F53
class BootOtaState final : public storage::IOtaState {
public:
    /// Reads the flag, which must outlive this object.
    // uses-cert: stamp GOLD CCC7-37C4-FC79-D70E
    explicit BootOtaState(const boot::IOtaState& update) noexcept
        : update_{update}
    {
    }

    // uses-cert: stamp GOLD 3665-7C74-19B2-20D4
    [[nodiscard]] storage::OtaActivity activity() const override
    {
        return update_.inProgress() ? storage::OtaActivity::Running
                                    : storage::OtaActivity::Idle;
    }

private:
    const boot::IOtaState& update_;
};

}  // namespace storage_health
