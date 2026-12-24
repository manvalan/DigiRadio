// uses-cert: stamp-file GOLD 6427-7607-11A5-BD0E
/// @file
/// The update flag of the boot path as the filesystem asks for it.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "storage/ota_state.hpp"

namespace storage_health {

/// storage::IOtaState over boot::IOtaState.
// uses-cert: stamp GOLD 0741-6EEA-3B50-1EF7
class BootOtaState final : public storage::IOtaState {
public:
    /// Reads the flag, which must outlive this object.
    // uses-cert: stamp GOLD 3353-271F-8B32-C919
    explicit BootOtaState(const boot::IOtaState& update) noexcept
        : update_{update}
    {
    }

    // uses-cert: stamp GOLD A272-3615-8B04-FE1D
    [[nodiscard]] storage::OtaActivity activity() const override
    {
        return update_.inProgress() ? storage::OtaActivity::Running
                                    : storage::OtaActivity::Idle;
    }

private:
    const boot::IOtaState& update_;
};

}  // namespace storage_health
