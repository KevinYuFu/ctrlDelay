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

- The full window, drawn: header, rhythm grid, shape curve, global controls.
- Steps toggle on and off when clicked.
- Bars drag up and down.
- Segments between bars bend.
- Knobs and toggles hold their values.
- Ships as a **Standalone app** as well as VST3 and AU, so the UI can be opened
  by double-clicking, without launching Ableton.

**Explicitly not in this stage:** any sound, saving and loading, host
automation, tempo sync.

**Done when:** the window can be opened in Ableton Live 12, resized, and every
control responds — and it looks like a plugin you would want to buy.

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
├── docs/                   This document
├── scripts/                One-command build and install
├── source/
│   ├── CtrlDelayProcessor  Talks to the DAW. Owns no logic of its own.
│   ├── CtrlDelayEditor     The window. Owns layout only, no drawing.
│   ├── model/              Plain data: the rhythm pattern, the shape curve.
│   │                       Knows nothing about audio or about drawing.
│   ├── engine/             The delay engine. Knows nothing about drawing.
│   └── ui/                 Everything you can see. Knows nothing about audio.
└── .github/workflows/      Builds every pull request automatically
```

**The rule that keeps this clean:** `model/` is the only folder the other two
are allowed to depend on. The UI never calls the engine, and the engine never
calls the UI. They both read the same model.

That is what makes the stages replaceable. Stage 2's naive engine can be thrown
away and rewritten in Stage 5 without a single line of UI code changing,
because the engine's only contract is "read the model, produce audio".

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
