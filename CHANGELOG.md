# Changelog

Notable changes to `deki-heltec-boards`. Engine and editor changes are in the
[engine changelog](https://github.com/dekiengine/deki-engine/blob/master/CHANGELOG.md).

A package's `minEngine` names the engine version it needs. Before 1.0 a
breaking change bumps the minor across the editor, the engine and every
package together, so a package with no changes of its own is still released
alongside one that has them.

## Unreleased

### Added
- **Heltec Vision Master T190** (`heltec_vision_master_t190`): the 1.9"
  320x170 ST7789V3 display, its backlight, the BOOT and USER buttons as Tab
  and Enter, and the SX1262 LoRa radio, pins from Heltec's schematic.
- `minEngine` 0.71.0. The buttons need deki-input's GPIO buttons, which are
  new.
