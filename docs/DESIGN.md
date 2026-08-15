# ctrlDelay — Design Document

This is the living plan for the plugin. It says what we are building, in what
order, and why. We update it as we go.

Read this first. Everything else in the repository should make sense once you
have read this page.

---

## 1. The idea in one paragraph

A normal delay repeats a sound at one fixed interval, over and over, getting
quieter each time. **ctrlDelay lets you program the exact rhythm of the
repeats instead.** You draw a rhythm on a grid — say, one echo a quarter note
later and another a dotted half note after that — and whatever audio comes in
gets replayed on that rhythm. On top of the rhythm you draw a **shape curve**
that controls how loud each echo is. The curve can fall (a normal decay), or
rise (a swell that gets louder over time), or do both.

---

## 2. Vocabulary

We use these words consistently everywhere — in the UI, in the code, and in
this document. If a word is not on this list, it should not appear in a class
name.

| Word | What it means |
| --- | --- |
| **Tap** | One echo. A single replay of the incoming audio at a specific time. |
| **Step** | One cell in the rhythm grid. A step is either on (there is a tap here) or off. |
| **Rhythm Pattern** | The whole grid: which steps are on, and how long the grid is. |
| **Grid Resolution** | How much musical time one step covers. Default is one eighth note. |
| **Shape Curve** | The line drawn across the grid that sets how loud each tap is. |
| **Curve Point** | A draggable point on the shape curve. Every step has one. |
| **Bend** | The curvature of the line between two curve points. Draggable. |
| **Nudge** | A small offset in milliseconds applied to one tap, to loosen the timing. |
| **Echo Plan** | Everything you drew, as one object: the rhythm pattern plus the shape curve. This is what gets saved, and what the engine reads. |
| **Dry** | The original incoming sound. |
| **Wet** | The echoes we generate. |

Deliberately **not** used: "feedback amount", "regen", "time", "sync" — each of
those means three different things in three different plugins.

---

## 3. How the rhythm and the curve fit together

This is the single most important design decision in the plugin, so it gets its
own section.

**The shape curve is the source of truth for loudness.** The bars you see in
the grid are the curve, drawn as bars. They are not a second, separate control.

That gives us two gestures on one object:

- **Drag a bar up or down** → you are moving that step's curve point.
  This is the gesture from Nasko's SpecComp harmonic levels.
- **Drag the space between two bars** → you are bending the line between
  those two curve points, convex or concave.
  This is the gesture from Serum 2's LFO editor.

So the same picture reads two ways: as a row of levels, and as a continuous
curve. One model, no duplicate state, nothing to keep in sync.

A step that is **off** still has a curve point. Turning the step on later picks
up the level the curve already had there, so the curve stays smooth and you
never have to re-draw it.

> **Open question for later:** should a step also get its own trim, separate
> from the curve, so you can duck one tap without deforming the shape? It is
> easy to add on top of this model. We are leaving it out until we have played
> with the plugin and know whether we miss it. See Stage 7.

---

## 4. The stages

Each stage is a separate branch, a separate pull request, and a separate build
you can load into Ableton. No stage depends on a later stage being finished.

### Stage 1 — The look and feel  *(current)*

**Goal:** the window looks right and feels right. No audio processing at all.

![The Stage 1 interface](images/stage-1-interface.png)

**What is in it**

- The whole window, drawn: header, the Echo Well, the readout line, the
  controls.
- Drag a bar to shape that step. Drag between two bars to bend the segment.
- Click a cell in the row below to switch a step on or off. Drag sideways to
  paint a run of them.
- Hovering an **off** step shows a ghost of the bar that clicking would create,
  at the height the curve already has there. That is how the plugin teaches its
  own central rule without a word of explanation.
- The line at the bottom always says what you are pointing at and what you can
  do to it. It replaces every tooltip.
- Step size, pattern length, and follow-host-tempo all work.
- Ships as a **Standalone app** as well as VST3 and AU, so the interface can be
  opened by double-clicking, without launching Ableton.

**Three decisions worth knowing about**

1. **The opening shape falls, sags, then swells back up.** A plain downward
   line would look like every other delay ever made, and the one thing that
   makes this plugin different would be invisible until somebody thought to try
   it. The shape is the demo.
2. **Violet, not orange.** Ableton's own chrome is heavily orange, and a warm
   plugin dissolves into the host around it. Warm sand is then spent on one
   thing only — the shape curve — so your eye finds it first every time. Pure
   white is spent on one thing only too: the input marker at time zero.
3. **The window reflows, it does not scale.** Resizing works everything out
   again from one number rather than stretching the picture. Stretching with a
   transform is the usual reason plugin interfaces go blurry, so it is done
   nowhere in this project.

**Explicitly not in this stage**

| Left out | Where it lands |
| --- | --- |
| Any sound at all | Stage 2 |
| Saving and loading with the project | Stage 6 |
| Host automation of the controls | Stage 6 |
| Preset browsing (the arrows are drawn but inert) | Stage 6 |
| The nudge lane (reserved and labelled, but empty) | Stage 4 |
| Keyboard control of the grid | Stage 3 |
| Escape to cancel a drag | Stage 3 |
| Hover and press animations | Stage 3 |

**Done when:** the window opens in Ableton Live 12, resizes, and every control
responds — and it looks like a plugin you would want to buy.

---

### Stage 2 — It makes sound

**Goal:** the simplest delay engine that actually works, end to end.

- One delay line per channel, long enough for the longest pattern.
- Taps read out of that delay line at the times the grid says.
- Each tap's loudness comes from the shape curve.
- Tempo comes from the host, so the rhythm locks to the Ableton transport.
- Dry / Wet mix and Output level work.

Deliberately naive: no feedback, no filtering, no interpolation cleverness. The
point is to prove the whole path works. The engine sits behind one interface so
a better implementation can replace it without touching the UI.

---

### Stage 3 — The curve becomes expressive

**Goal:** make the shape curve genuinely good to draw with.

- Bendable segments with proper tension maths, not just straight lines.
- Swells upward work correctly, including gain safety so a swell cannot blow up
  the output.
- Level read-out in decibels while dragging, so "exact decay" really is exact.
- Right-click a point to reset it; double-click the curve to reset the shape.
- A few starting shapes to pick from (linear fall, exponential fall, swell).

---

### Stage 4 — Rhythm resolution and human feel

**Goal:** get past the eighth-note default.

- Grid Resolution selector: 1/4, 1/8, 1/16, plus dotted and triplet variants.
- Pattern length: how many steps before the pattern ends.
- **Nudge:** a per-step offset in milliseconds, so taps can sit slightly ahead
  of or behind the grid. This is what makes it feel human rather than machined.
- A global "humanise" amount that applies gentle random nudge across all taps.

---

### Stage 5 — Repeats and feedback

**Goal:** let patterns continue past their first pass.

- Repeat count: play the whole pattern N times, each pass scaled by the curve.
- Or true feedback: taps feed back into the delay line.
- These are two genuinely different musical behaviours. We will decide which
  one (or both) after Stage 3, when we can hear it.

---

### Stage 6 — State, presets, and automation

**Goal:** the plugin behaves like a real product inside a project.

- The rhythm pattern and shape curve save and load with the Ableton project.
- Host automation for the global controls.
- A preset system with a handful of factory presets.
- Undo for grid and curve edits.

---

### Stage 7 — Sound design extras

Ideas, not commitments. Picked from once the core is solid.

- Per-tap pan, so echoes move across the stereo field.
- Per-tap pitch shift, filtering, or saturation.
- Reverse taps.
- Ping-pong mode.
- Freeze: hold the current buffer and keep echoing it.
- Per-step trim, separate from the curve (see the open question in Section 3).
- MIDI-triggered patterns.

---

## 5. Technology choices

| Choice | What we picked | Why |
| --- | --- | --- |
| Framework | **JUCE 8.0.15** | The standard for audio plugins. One codebase gives us VST3, Audio Unit, and a standalone app. JUCE 9 exists but shipped in July 2026, so every doc and forum answer still assumes 8.x. Upgrading later is one line in `cmake/FetchJUCE.cmake`. |
| Language | **C++20** | What JUCE is written in. Audio processing has to run in real time, which rules out garbage-collected languages. |
| Build | **CMake + Ninja** | Works without Xcode installed, works identically in CI, and needs no project files checked in. |
| UI | **Drawn with JUCE's own graphics** | A web-view UI would be easier to style but adds a second language, a bundling step, and a slower window inside Ableton. Our UI is two custom editors and some knobs — worth drawing directly. |
| Getting JUCE | **Downloaded by CMake** | A fresh clone builds with no submodule commands to remember. |

**Formats we build:** VST3, Audio Unit, and Standalone.
The standalone app is for us — it opens the UI instantly without Ableton, which
makes reviewing the look and feel much faster.

---

## 6. How the code is organised

The shape of the repository, and the one rule each folder follows.

```
ctrlDelay/
├── CMakeLists.txt          Project-wide build settings
├── cmake/                  Build helpers (the JUCE version is pinned here)
├── assets/                 The two embedded fonts, and their licences
├── docs/                   This document
├── scripts/                One-command build and install
├── source/
│   ├── CtrlDelayProcessor  Talks to the DAW. Owns the state, owns no logic.
│   ├── CtrlDelayEditor     The window. Owns layout and wiring, draws nothing.
│   ├── model/              Plain data. Knows nothing about audio or drawing.
│   ├── engine/             The delay engine (Stage 2). Never draws.
│   └── ui/                 Everything you can see. Never touches audio.
└── .github/workflows/      Builds every pull request automatically
```

**The rule that keeps this clean:** `model/` is the only folder the other two
are allowed to depend on. The interface never calls the engine, and the engine
never calls the interface. They both read the same model.

That is what makes the stages replaceable. Stage 2's naive engine can be thrown
away and rewritten in Stage 5 without a single line of interface code changing,
because the engine's only contract is "read the model, produce audio".

### What each file is for

**`source/model/`** — plain data, no JUCE drawing, nothing that allocates.

| File | What it is |
| --- | --- |
| `RhythmPattern` | Which steps play an echo, how many there are, how long a step is |
| `ShapeCurve` | A height per step, and a bend per segment between them |
| `EchoPlan` | Holds both, and keeps them the same length |
| `GlobalSettings` | Repeats, mix, output, and whether we follow the host's tempo |

**`source/ui/`** — everything you can see.

| File | What it is |
| --- | --- |
| `Theme` | The name of every colour and every measurement. No values, just names |
| `CtrlDelayLookAndFeel` | The only file with a colour value in it. Also draws the dials |
| `PluginFonts` | Loads the two embedded typefaces, once |
| `ColumnMap` | The one place that answers "where on screen is step N" |
| `WellBands` | The one place that answers "where down the well is each band" |
| `GridCanvas` | The still parts: the card, the grid lines, the ruler, the numbers |
| `EchoBarField` | The bars and the curve. Owns the two shaping gestures |
| `StepGateRow` | The row of on/off cells. The only place a step is switched |
| `HoverGlassLayer` | The column tracker, the ghost preview, the value label |
| `ReadoutBanner` | The line that says what you are pointing at, in words |
| `HeaderBar` | Name, preset, step size, pattern length, host tempo |
| `ControlTile` | One dial in a card. Built once, used three times |
| `PatternActionTile` | Clear steps, and the Reset shape menu |
| `SentencePainter` | Draws a line mixing words and numbers in two typefaces |
| `HoverState` | The small value that says what the pointer is over |

**Why hit targets can never overlap.** `EchoBarField` and `StepGateRow` are
separate components occupying separate bands of the window. Everything in one
can only ever mean "how loud", everything in the other can only ever mean "on
or off". There is no mode to switch and no click that could plausibly mean
either — the separation is structural, not a rule someone has to remember.

---

## 7. Open questions

Things we have deliberately not decided yet. Each one is cheap to change later
because of where the seam sits.

1. **Per-step trim on top of the curve?** See Section 3. Decide after Stage 3.
2. **Repeats or true feedback, or both?** See Stage 5. Decide by ear.
3. **Plugin identity.** `ctrl audio` and the bundle ID `com.ctrlaudio.ctrldelay`
   are placeholders. They are set in one place, `source/CMakeLists.txt`.

---

## 8. Change log

| Date | Change |
| --- | --- |
| 2026-08-14 | First version. Stages 1–7 laid out, Stage 1 begun. |
