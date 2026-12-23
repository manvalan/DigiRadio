/**
 * @file    chip_temp.hpp
 * @brief   Temperatures the board can read without extra parts: the
 *          ESP32-S31 die sensor and the BQ25896 thermal regulation flag.
 *          Used by the test images to log heat during a test.
 */
#pragma once

#include <string>

namespace chip_temp {

/**
 * @brief   One line: ESP32-S31 die temperature in degrees C (silicon, not
 *          air) and whether the BQ25896 is in thermal regulation.
 * @param   when  label at the start of the line (inizio, dopo linea 3...).
 */
[[nodiscard]] std::string snapshot(const char* when);

} // namespace chip_temp
