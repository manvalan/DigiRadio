// uses-cert: stamp-file GOLD BA53-C8D2-C6D9-15EB
// One request at a time, in the order asked: the radio's HTTP server runs
// on one task with seven sockets, and the app is another client.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  // Runs the tasks it is given one after the other. A task that fails does
  // not stop the ones after it.
  DR.RequestQueue = class RequestQueue {
    // An empty queue.
    // uses-cert: stamp GOLD CC5D-6FC3-92D0-5B69
    constructor() {
      this.tail = Promise.resolve();
      this.waiting = 0;
    }

    // Resolves to what task() resolves to, once every earlier task ended.
    // uses-cert: stamp GOLD 3608-F5CC-A63A-FE72
    run(task) {
      this.waiting += 1;
      // uses-cert: stamp GOLD 9297-C8FB-4B2C-566A
      const result = this.tail.then(() => task());
      // uses-cert: stamp GOLD 7C94-996A-2A6A-36B0
      const done = () => {
        this.waiting -= 1;
      };
      this.tail = result.then(done, done);
      return result;
    }

    // How many tasks are queued or running.
    // uses-cert: stamp GOLD E80C-695C-B039-1139
    pending() {
      return this.waiting;
    }
  };
}
