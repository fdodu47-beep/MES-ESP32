# Engine packages (`.mesx`)

> Copy for reference. The authoritative version lives in the [doeklong-common](https://github.com/fdodu47-beep/doeklong-common/tree/main/specs) repository.

Draft 0.1 · [Deutsch](engine-package.de.md)

An engine is a file, not a program: it describes which blocks from [`mes-dsp`](https://github.com/fdodu47-beep/doeklong-common/tree/main/mes-dsp) are wired together and how. MES-ESP32 and MES-VCV contain the same blocks as native code and build the graph when loading a package.

## Package layout

A package is a ZIP archive with the extension `.mesx`.

| File | Content | Required |
| --- | --- | --- |
| `engine.json` | Graph, macros, metadata, CPU figures ([schema](https://github.com/fdodu47-beep/doeklong-common/blob/main/schemas/mesx-engine.schema.json)) | yes |
| `presets/bank-0.json` | up to 128 presets (values per macro and block parameter) | yes |
| `patterns/bank-0.json` | up to 128 patterns for the step sequencer | no |
| `demo.ogg` | short sound example for the web interface and GitHub | no |
| `README.md` | description, English with optional `README.de.md` | no |
| `SHA256SUMS` | checksums of all other files | yes |

## Fields of `engine.json`

| Field | Meaning |
| --- | --- |
| `format` | Version of this package format; MES loads known major versions only |
| `id`, `name`, `version`, `author` | Identity of the engine, `id` in reverse notation, e.g. `doeklong.material-fm` |
| `requires.dsp` | Minimum version of `mes-dsp` |
| `voices` | Voice count per platform profile (`esp32s3`, `esp32p4-ws43`, `vcv`) |
| `nodes` | Blocks with `id`, `type` and start values (`params`) |
| `wires` | Connections `from` output `to` input, optional `amount` (modulation depth) |
| `macros` | Up to 8 macros, one per encoder; each controls one or more parameters with range and curve |
| `cpu` | Costs computed by the editor: per voice and fixed, in CU (see [blocks](blocks.md)); informative only |

See [`examples/material-fm/engine.json`](https://github.com/fdodu47-beep/doeklong-common/blob/main/examples/material-fm/engine.json).

## Loading and checking

MES loads an engine only if every check passes; otherwise the current engine stays active and the web interface shows the reason.

1. **Upload:** `.mesx` through the web interface (ESP32) or a file dialog (VCV).
2. **Integrity:** check SHA-256 of all files against `SHA256SUMS`, as with OTA updates.
3. **Version:** check `format` and `requires.dsp` against the built-in library; an unknown block aborts with its name.
4. **Graph:** no open required inputs, no feedback without a delay element, every macro parameter exists.
5. **CPU:** recompute costs from the block list of the device (never trust the figure in the package). Above the budget, the device reduces the voice count and reports it; below one voice the load is aborted.
6. **Build:** create the blocks in memory, copy presets and patterns into the bank.
7. **Switch:** at a block boundary with a short fade (about 10 ms) to avoid clicks.

## Storage

| Device | Location |
| --- | --- |
| MES mini (ESP32-S3) | LittleFS in flash |
| MES pro (ESP32-P4, Waveshare 4.3") | microSD card |
| MES-VCV | user folder of the plugin |

## Open points

- Should factory engines also ship as `.mesx`, so they are identical in VCV?
- Own graphical editor in MES-VCV, or editing through the modular engine of the web interface?
