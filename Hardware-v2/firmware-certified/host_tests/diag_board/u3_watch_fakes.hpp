// uses-cert: stamp-file GOLD 6508-307C-607C-5F4C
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
// uses-cert: stamp GOLD 6C06-E5C6-DB8C-4DBC
core::Instant<core::ms> at(core::Delay<core::ms> sinceBoot)
{
    return core::Instant<core::ms>{sinceBoot};
}

/// What the boot found on a good part.
// uses-cert: stamp GOLD 8CC1-37D1-C273-5731
storage::U3Look goodLook()
{
    return {.outcome = {},
            .identity = {.part = storage::FlashPart::Gd25q128,
                         .readId = diag_test::kGd25q128Id},
            .probe = U3Probe::read(diag_test::kGd25q128Id)};
}

/// What the boot found when no ID came.
// uses-cert: stamp GOLD DE97-F5CB-B73C-7B7A
storage::U3Look badLook()
{
    return {.outcome = std::unexpected{platform::PlatformError::Driver},
            .identity = {},
            .probe = U3Probe::failed()};
}

/// The chip as its owner answers it.
// uses-cert: stamp GOLD 96AB-6492-54F4-8066
class FakeIdentity final : public storage::IExternalFlashIdentity {
public:
    // uses-cert: stamp GOLD 78E4-84CD-6303-6A9B
    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId() override
    {
        count.noteRead();
        return answer;
    }

    platform::PlatformResult<storage::JedecId> answer{diag_test::kGd25q128Id};
    diag_test::ReadCount count;
};

}  // namespace u3_watch_test
