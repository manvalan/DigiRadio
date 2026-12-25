// uses-cert: stamp-file GOLD 9A6F-DCEB-060A-B997
// The three tabs, by the address fragment (#ascolta, #stazioni, #radio),
// and the sheets, opened by any button with data-open.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  const dom = DR.dom;

  // Shows one screen at a time and opens the sheets.
  DR.Router = class Router {
    // onSheet(name) is called when a sheet opens, to read what it shows.
    // uses-cert: stamp GOLD C6D4-5B47-887F-6E56
    constructor(onSheet) {
      this.onSheet = onSheet;
    }

    // Connects the address, the sheet buttons and the close buttons.
    // uses-cert: stamp GOLD 38BD-4326-3BA7-C81C
    bind() {
      // uses-cert: stamp GOLD 7B92-78CC-30D7-C5D1
      window.addEventListener("hashchange", () => this.show());
      // uses-cert: stamp GOLD 4CD1-A35B-E4B2-EDA9
      document.querySelectorAll("[data-open]").forEach((button) =>
        button.addEventListener("click",
          // uses-cert: stamp GOLD B6BD-925C-296E-52BF
          () => this.open(button.dataset.open)));
      // uses-cert: stamp GOLD 6C06-4005-DAA8-2DCA
      document.querySelectorAll("[data-close]").forEach((button) =>
        button.addEventListener("click",
          // uses-cert: stamp GOLD 8869-7C57-2F0A-62F5
          () => button.closest("dialog").close()));
      this.show();
    }

    // The screens the radio can serve, in the order of the tabs.
    // uses-cert: stamp GOLD 67DC-1110-28AB-D75C
    screens() {
      return [...document.querySelectorAll("[data-screen]")]
        // uses-cert: stamp GOLD 7648-0645-1A5E-25B6
        .filter((screen) => screen.dataset.part === undefined ||
          !screen.dataset.hiddenPart);
    }

    // Shows the screen of the address, or the first one it can.
    // uses-cert: stamp GOLD 3E2D-19E1-857E-F195
    show() {
      const screens = this.screens();
      const wanted = window.location.hash.slice(1);
      // uses-cert: stamp GOLD D2DF-1109-0BA6-6C01
      const shown = screens.find((screen) => screen.id === wanted) ||
        screens[0];
      // uses-cert: stamp GOLD 5C49-78B1-68BB-9C15
      document.querySelectorAll("[data-screen]").forEach((screen) =>
        dom.show(screen, screen === shown));
      // uses-cert: stamp GOLD C10A-43FD-3D08-2A38
      document.querySelectorAll("[data-tab]").forEach((tab) =>
        tab.setAttribute("aria-current",
          tab.dataset.tab === shown.id ? "page" : "false"));
    }

    // Opens a sheet and asks for its values.
    // uses-cert: stamp GOLD AE14-8CF0-AA94-4320
    open(name) {
      dom.byId(`sheet-${name}`).showModal();
      this.onSheet(name);
    }
  };
}
