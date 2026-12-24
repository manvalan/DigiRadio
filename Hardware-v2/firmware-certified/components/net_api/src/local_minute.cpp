// uses-cert: stamp-file GOLD 913B-B626-5C40-8F03
/// @file
/// The calendar day of Rome beside the hour that RomeTime gives.

#include "api/local_minute.hpp"

#include <array>
#include <cstdio>

#include "api/timer_constants.hpp"
#include "svc/clock_constants.hpp"
#include "svc/rome_time.hpp"

namespace api {

// uses-cert: stamp GOLD 1839-1BD0-DE2E-F3C6
LocalMinute romeMinuteOf(svc::UtcTime utc)
{
    const auto offset = svc::RomeTime::isSummer(utc) ? svc::kRomeSummerOffset
                                                     : svc::kRomeWinterOffset;
    const std::chrono::sys_seconds local{
        core::toChrono((utc + offset).fromOrigin())};
    const svc::LocalTime time = svc::RomeTime::fromUtc(utc);
    return {std::chrono::floor<std::chrono::days>(local), time.hour,
            time.minute};
}

// uses-cert: stamp GOLD EA38-ED49-69DF-59B0
std::string writeLocalMinute(const LocalMinute& local)
{
    std::array<char, kLocalMinuteRoom> text{};
    std::snprintf(text.data(), text.size(), kLocalMinuteForm,
                  static_cast<int>(local.date.year()),
                  static_cast<unsigned>(local.date.month()),
                  static_cast<unsigned>(local.date.day()), local.hour.value(),
                  local.minute.value());
    return text.data();
}

}  // namespace api
