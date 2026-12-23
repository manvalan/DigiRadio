// uses-cert: stamp-file GOLD 92ED-7B15-7083-C9BF
/// @file
/// The boot looks and the chip that the tests of the watch of U3 share.
#pragma once

#include <expected>

#include "core/monotonic_clock.hpp"
#include "diag_board_test_constants.hpp"
#include "diag_fakes.hpp"
#include "storage/external_flash_identity.hpp"
#include "storage/u3_boot_look.hpp"

namespace u3_watch_test {

using storage::U3Probe;

/// An instant of the clock.
// uses-cert: stamp GOLD 5941-83AF-07C6-8D48
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// What the boot found on a good part.
// uses-cert: stamp GOLD FB0E-5A6C-0FBC-B804
storage::U3Look goodLook()
{
    return {.outcome = {},
            .identity = {.part = storage::FlashPart::Gd25q128,
                         .readId = diag_test::kGd25q128Id},
            .probe = U3Probe::read(diag_test::kGd25q128Id)};
}

/// What the boot found when no ID came.
// uses-cert: stamp GOLD A547-614C-7EF0-3EAF
storage::U3Look badLook()
{
    return {.outcome = std::unexpected{platform::PlatformError::Driver},
            .identity = {},
            .probe = U3Probe::failed()};
}

/// The chip as its owner answers it.
// uses-cert: stamp GOLD 385A-3D9E-D154-7D68
class FakeIdentity final : public storage::IExternalFlashIdentity {
public:
    // uses-cert: stamp GOLD 3B0E-1829-F8B1-63CB
    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId() override
    {
        count.noteRead();
        return answer;
    }

    platform::PlatformResult<storage::JedecId> answer{diag_test::kGd25q128Id};
    diag_test::ReadCount count;
};

}  // namespace u3_watch_test
