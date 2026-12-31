# Old (v1) settings files and how the old firmware used them

Tandula Machine Works (fictional) · Controls team, Raipur · 2 December 2026

> Data notice: all data is synthetic and created for Torodo. The mills, settings files and reject logs are made up.

Before firmware 3, a TS-64 had no recipes. A mill set a few numbers in a settings file (`.ini`), and the firmware applied them in a fixed order. Before a mill moves to firmware 3, its settings must become a TRL v2 recipe that **decides exactly as the old firmware did**, grain by grain, reason by reason. Otherwise the mill's reject rate changes overnight, and so does its price.

`trl convert <file.ini>` does this. You write it in `src/convert.cpp`.

---

## Reading the file (rules V1 to V6)

**V1 Lines and comments.** The file is text, one setting per line. A `;` or `#` anywhere on a line starts a comment that runs to the end of the line. Blank lines are ignored. Spaces and tabs (and a carriage return) at both ends of a name or value are ignored.

**V2 Sections.** A line `[name]` starts a section. Section names ignore case: `[REJECT]` and `[reject]` are the same section. Settings before the first section belong to no section and are ignored.

**V3 Settings.** A line `key = value` sets a key in the current section. Key names ignore case. A line that is not blank, not a section and has no `=` means the file is damaged: **refuse it** (throw `std::runtime_error`). An empty value (`min_width_mm =`) means "not set". If the same key appears twice in a section, the **later** line counts (an empty later line un-sets the key).

**V4 Unknown things.** Sections and keys not listed below are ignored. The old firmware ignored them too.

**V5 Numbers.** Digits with at most one decimal separator, which may be `.` or `,` (some service PCs were set to a locale that writes `4,9`). There must be at least one digit on each side of the separator. No sign, no spaces inside. Anything else: refuse the file.

**V6 Yes and no.** `yes`, `true`, `1` mean yes; `no`, `false`, `0` mean no; any mix of capital letters is fine. Anything else: refuse the file.

## What the old firmware did (rules V7 and V8)

**V7 `[sorter]`.**
- `firmware` is required (a number, V5). Without it, refuse the file.
- `mill` is the mill's name. If it is not set, use the settings file's name (for example `kurmel.ini`). A name with a `"` in it cannot go into a recipe: refuse the file.

**V8 `[reject]`.** The old firmware checked a grain in **this fixed order**. The first check that matches decides. Any key that is not set skips its check.

| Order | Key | Value | What the old firmware did |
| --- | --- | --- | --- |
| 1 | `lanes_off` | lane numbers separated by commas; only whole numbers (digits only); empty items are ignored | grains in these lanes are **accepted** at once (their valves are disconnected) |
| 2 | `stones`, `paddy`, `husk` | yes / no | reject as **foreign** if the grain's hint is a kind that is set to yes |
| 3 | `max_yellow` | number | reject as **discoloured** when `r - b` is **more than** the value |
| 4 | `min_length_mm` | number (mm) | reject as **broken** when the length is **below** the value. **Firmware older than 2.0 first rounded the length to one decimal, halves away from zero** (so with 4,9 a grain of 4.86 mm counted as 4.9 mm and was not broken) |
| 5 | `max_chalk_pct` | number (%) | reject as **chalky** when chalk is **at or above** the value (note: at or above, unlike yellow) |
| 6 | `min_width_mm` | number (mm) | reject as **thin** when the width is **below** the value |
| 7 | | | otherwise accept |

`lanes_off = 12, 13,` means lanes 12 and 13. `lanes_off = 1.5` must be refused.

## What `convert_v1` must return (rule V9)

- A TRL v2 recipe whose header is `recipe "<mill> legacy settings" version 2;`.
- It must pass `trl check` with **no errors and no warnings**.
- For **every possible grain** it must make the same decision with the same reason as the old firmware (V8). In particular, rule order, `>` versus `>=`, units on the numbers, and the length rounding of old firmware all matter.
- How the recipe looks (spacing, comments, how you write each condition) is up to you.

Example: this settings file

```
[sorter]
mill = Demo Mill
firmware = 2.4
[reject]
stones = yes
max_chalk_pct = 20
```

could become

```
# Converted from demo.ini (firmware 2.4).
recipe "Demo Mill legacy settings" version 2;
reject "foreign" when hint in {stone};
reject "chalky" when chalk >= 20%;
accept otherwise;
```

## How you know it is right

Each mill in `data/legacy/` comes with the old firmware's **reject log** for the same grains that are in `data/grains/<mill>.csv`: `data/legacy/<mill>_rejects.csv`, with one line `id,reason` for every grain the old firmware rejected. Every grain that is not in the log was accepted.

`tests/test_runs.cpp` converts each mill's file, runs it on the grains, and requires **zero differences** from the log. The CI workflow does the same with the real tool and `compare_rejects`:

```
trl convert data/legacy/kurmel.ini build/converted/kurmel.trl
trl run build/converted/kurmel.trl data/grains/kurmel.csv build/converted
compare_rejects build/converted/kurmel_decisions.csv data/legacy/kurmel_rejects.csv
```

`compare_rejects` prints `same=... different_reason=... only_converted=... only_legacy=... differences=0` and up to ten grains that differ.
