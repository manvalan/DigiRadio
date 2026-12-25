// uses-cert: stamp-file GOLD FDDB-B061-7DAC-B0C6
// Periodic reads of the radio: only while the page is visible, and never
// during a long operation (a scan, a seek, the speaker), as in the app.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // Runs each read at its period; the clock is the window's timers or a
  // fake one in the tests.
  DR.Poller = class Poller {
    // No read yet; start() begins them.
    // uses-cert: stamp GOLD DE44-53FA-3E01-64C2
    constructor(clock) {
      this.clock = clock;
      this.jobs = [];
      this.running = false;
      this.holds = 0;
      this.round = 0;
    }

    // Adds a read that runs every everyMs, the first one at start().
    // uses-cert: stamp GOLD 733C-9A20-6875-9A57
    every(everyMs, read) {
      this.jobs.push({ everyMs, read, timer: null });
    }

    // Runs every read now, then at its period. Starting twice is one start.
    // uses-cert: stamp GOLD 0322-1303-21D2-26AD
    start() {
      if (this.running) {
        return;
      }
      this.running = true;
      this.round += 1;
      // uses-cert: stamp GOLD 0831-01CA-7EBA-4CF6
      this.jobs.forEach((job) => this.schedule(job, 0));
    }

    // No read runs until the next start().
    // uses-cert: stamp GOLD 8AD0-E101-B75E-A450
    stop() {
      this.running = false;
      // uses-cert: stamp GOLD F72A-EA07-4BED-52F9
      this.jobs.forEach((job) => this.clock.clearTimeout(job.timer));
    }

    // Runs work with the reads held, so that they do not wait in the queue
    // behind it; resolves to what work resolves to.
    // uses-cert: stamp GOLD E693-CDA1-567A-4A18
    async during(work) {
      this.holds += 1;
      try {
        return await work();
      } finally {
        this.holds -= 1;
      }
    }

    // The next round of one read, in the current start.
    // uses-cert: stamp GOLD 8415-4B13-DBAA-6742
    schedule(job, delayMs) {
      const round = this.round;
      // uses-cert: stamp GOLD 5E7D-533E-C13C-613F
      job.timer = this.clock.setTimeout(() => this.tick(job, round),
        delayMs);
    }

    // One round: the read, unless held, then the next round. A read that
    // ends after a stop, or after a stop and a new start, schedules nothing:
    // the new start already did.
    // uses-cert: stamp GOLD A510-5685-BC50-C11E
    async tick(job, round) {
      if (this.holds === 0) {
        await job.read();
      }
      if (this.running && round === this.round) {
        this.schedule(job, job.everyMs);
      }
    }
  };
}
