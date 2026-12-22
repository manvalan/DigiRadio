/**
 * @file    i2s_journal.hpp
 * @brief   Progress journal of the I2S line test in NVS, so a reset in the
 *          middle of a run does not lose where it stopped and what it had
 *          measured. Namespace "i2s_prog", used only by the test image.
 */
#pragma once

#include <string>

namespace i2s_journal {

/** Starts a run: clears the previous journal. */
void begin();
/** Records the step about to run, with uptime, heap and stack left. */
void step(const char* name);
/** Keeps the report so far (cut to what NVS takes). */
void partial(const std::string& reportSoFar);
/** Run finished normally: journal cleared. */
void end();
/** Text about a run that did not finish, or empty. Read before begin(). */
[[nodiscard]] std::string previousRun();

} // namespace i2s_journal
