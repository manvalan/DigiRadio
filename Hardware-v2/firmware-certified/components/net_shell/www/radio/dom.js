// uses-cert: stamp-file GOLD C796-FA5D-EA42-957E
// Small helpers over the document. Text from the radio (station names,
// networks, speakers) is only ever set with textContent.
"use strict";
{
  const DR = globalThis.DR || (globalThis.DR = {});

  DR.dom = Object.freeze({
    // The element with this id.
    // uses-cert: stamp GOLD 64E6-E76C-0C51-B54A
    byId: (id) => document.getElementById(id),

    // A new element with its text and class.
    // uses-cert: stamp GOLD FB61-212A-3B11-FF5B
    make: (tag, text = "", className = "") => {
      const element = document.createElement(tag);
      element.textContent = text;
      element.className = className;
      return element;
    },

    // A button that calls onClick when pressed.
    // uses-cert: stamp GOLD 1ED6-38CB-12B0-5F5E
    button: (text, onClick, className = "") => {
      const element = DR.dom.make("button", text, className);
      element.type = "button";
      element.addEventListener("click", onClick);
      return element;
    },

    // Shows or hides an element.
    // uses-cert: stamp GOLD EB9D-E663-64E4-712A
    show: (element, visible) => {
      element.hidden = !visible;
    },

    // One line for the person, in the status line of a screen.
    // uses-cert: stamp GOLD C25F-5BCE-A504-A236
    say: (id, text) => {
      DR.dom.byId(id).textContent = text;
    },

    // Replaces the children of the element with these.
    // uses-cert: stamp GOLD 1B9C-E0E4-7F84-0705
    fill: (element, children) => {
      element.replaceChildren(...children);
    },
  });
}
