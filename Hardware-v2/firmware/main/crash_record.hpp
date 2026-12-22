/**
 * @file    crash_record.hpp
 * @brief   Last words of the test image across a reset. A reset sends the
 *          board back to the safe firmware, so the reason must be kept by
 *          the test image itself: a record in RTC memory (kept by a reset,
 *          not by a power loss) written by the panic handler, the task
 *          watchdog and a 250 ms heartbeat; copied to NVS at the next boot
 *          of the test image. Test image only.
 */
#pragma once

#include <string>

namespace crash_record {

/** At boot of the test image: a record left by the previous run goes to NVS
 *  (namespace i2s_prog, key "crash") and the RTC record is cleared. */
void takeOverAtBoot();
/** Start of a run: record armed, heartbeat on. */
void arm();
/** Name of the step now running, also kept in RTC memory. */
void step(const char* name);
/** End of a run: record disarmed, heartbeat off. */
void disarm();

} // namespace crash_record
