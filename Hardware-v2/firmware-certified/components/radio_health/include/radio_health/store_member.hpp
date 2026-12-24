// uses-cert: stamp-file GOLD 69A4-BE19-1988-678F
/// @file
/// The "store" member of the radio object, written from the store report.
#pragma once

#include <string>

#include "radio/store_report.hpp"

namespace radio_health {

/// The report as a JSON object. An absent store holds only its state; an
/// image holds "ok":false only when its CRC differs. Pure.
[[nodiscard]] std::string renderStoreMember(const radio::StoreReport& store);

}  // namespace radio_health
