/**
 * @file     diag_api.hpp
 * @brief    Full board diagnostics for GET /api/diag.
 *
 * @author   Michele Bigi
 * @date     2026-12-20
 */
#pragma once

#include <string>

namespace diag_api {

/**
 * @brief    json — run every read-only check and report it.
 *
 * @dname    json
 * @return   {"ok", "passed", "failed", "skipped", "serial", "firmware",
 *           "checks":[{"name","status","detail"}], "system"}.
 * @pubstate reads I2C, two ADAU1452 registers and boot status; changes
 *           nothing.
 *
 * @author   Michele Bigi
 * @date     2026-12-20
 */
[[nodiscard]] std::string json();

} // namespace diag_api
