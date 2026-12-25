// uses-cert: stamp-file GOLD 0AAC-C6B0-41F4-AB27
/// @file
/// Copies one page of the history.

#include "api/electrical_history_page.hpp"

#include <algorithm>

namespace api {

// uses-cert: stamp GOLD 7D05-84CA-5458-0DDA
HistoryPage pageOf(
    const power::ElectricalHistory& history,
    power::UptimeMinute from) noexcept
{
    HistoryPage page;
    page.total = history.size();
    const std::size_t first = history.since(from);
    page.count = std::min(page.total - first, page.rows.size());
    for (std::size_t row = 0; row < page.count; ++row) {
        page.rows[row] = {history.minuteAt(first + row),
                          history.at(first + row)};
    }
    if (first + page.count < page.total) {
        page.next = history.minuteAt(first + page.count);
    }
    return page;
}

}  // namespace api
