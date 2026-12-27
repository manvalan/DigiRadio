// uses-cert: stamp-file GOLD 9C12-35D2-258D-4E94
/// @file
/// The commands that read and write single properties of the Si4684, for
/// the trial image. The release composes no route that sends them.
#pragma once

#include <variant>

#include "radio/property_address.hpp"

namespace radio {
namespace command {

/// Read one property of the running application.
// uses-cert: stamp GOLD 39D3-0350-FBBF-D3AE
struct ReadProperty {
    /// Which one.
    PropertyAddress address;
};

/// Write one property of the running application, and send it again after
/// the plan of the band at every boot while the trial keeps it.
// uses-cert: stamp GOLD 0D59-2512-1348-1185
struct WriteProperty {
    /// Which one; never a protected address.
    PropertyAddress address;
    /// The value.
    PropertyWord word;
};

/// Read TEST_GET_RSSI of the tuned frequency.
// uses-cert: stamp GOLD CD29-E9C0-A3AE-5986
struct ReadTestRssi {};

/// Forget every write: the factory values come back at the next boot of
/// each band.
// uses-cert: stamp GOLD 74AF-817B-6AA5-5797
struct ForgetWrites {};

/// One of the four.
using ChipProperty =
    std::variant<ReadProperty, WriteProperty, ReadTestRssi, ForgetWrites>;

}  // namespace command
}  // namespace radio
