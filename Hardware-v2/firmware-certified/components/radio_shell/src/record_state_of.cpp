// uses-cert: stamp-file GOLD 8EF6-EB9A-4F37-A34B
/// @file
/// What a failed NVS read says about a calibration record.

#include "radio_shell/record_state_of.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 7E53-D0B1-A005-B8FA
radio::RecordState recordStateOf(boot_shell::BlobError error) noexcept
{
    return error == boot_shell::BlobError::TooLarge
               ? radio::RecordState::Corrupt
               : radio::RecordState::Unreadable;
}

}  // namespace radio_shell
