# Third-party code of the certified firmware

Code we did not write stays here, outside `firmware-certified/`, so it is
never certified, excluded or authorized. Each entry is a git submodule
pinned to a release commit; `pins.txt` repeats the commit and CI fails
when the submodule points elsewhere.

| Submodule | Component used | Version | Commit |
|---|---|---|---|
| `esp-protocols` | `components/mdns` | tag `mdns-v1.16.1` | `890f820c0d7768fe561adc9d3e39591a160d86b6` |

The firmware build takes them through `EXTRA_COMPONENT_DIRS` with the
component manager off (`IDF_COMPONENT_MANAGER=0`, set by the project).

To fetch them after a clone:

    git submodule update --init Hardware-v2/third_party/esp-protocols

To update one: check out the new release tag inside the submodule, change
the line in `pins.txt` and the table above, commit all three together.
