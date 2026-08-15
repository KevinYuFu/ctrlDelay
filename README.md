# ctrlDelay

A delay plugin whose echoes follow a rhythm you program, rather than repeating
at one fixed interval.

You draw the rhythm on a grid, and you draw a curve over that grid to control
how loud each echo is. The curve can fall away like a normal delay, or rise, so
the echoes can swell instead of fade.

**Status: Stage 1 — the interface only. It does not process audio yet.**

![The ctrlDelay interface](docs/images/stage-1-interface.png)

For what is being built and in what order, read **[docs/DESIGN.md](docs/DESIGN.md)**.

---

## Trying it out

The easiest way is to download a finished build. Open any pull request, go to
the **Checks** tab, download **ctrlDelay-mac**, and double-click
**Install.command** inside it. That puts the plugin where Ableton will find it.

To see the interface without opening Ableton at all, double-click
**ctrlDelay.app** in the same folder.

## Building it yourself

You need [CMake](https://cmake.org) and [Ninja](https://ninja-build.org). On a
Mac with Homebrew:

```sh
brew install cmake ninja
```

Then:

```sh
./scripts/build.sh
```

That builds the plugin, installs it into `~/Library/Audio/Plug-Ins`, and opens
the standalone app so you can see it straight away.

The first build downloads JUCE and takes a few minutes. Later builds only
recompile what changed and take seconds.

| Command | What it does |
| --- | --- |
| `./scripts/build.sh` | Release build, installed, standalone opened |
| `./scripts/build.sh --debug` | Debug build — compiles faster, runs slower |
| `./scripts/build.sh --clean` | Delete the build folder and start fresh |
| `./scripts/build.sh --no-open` | Build and install without opening the app |

## What gets built

| Format | Where it goes | What it is for |
| --- | --- | --- |
| VST3 | `~/Library/Audio/Plug-Ins/VST3` | Ableton Live |
| Audio Unit | `~/Library/Audio/Plug-Ins/Components` | Logic, and Ableton on Mac |
| Standalone | inside the build folder | Checking the interface without a DAW |

## Where the code lives

| Folder | What is in it |
| --- | --- |
| `source/model` | Plain data: the rhythm pattern and the shape curve. No audio, no drawing. |
| `source/engine` | The delay engine. No drawing. |
| `source/ui` | Everything you can see. No audio. |
| `docs` | The design document. |
| `scripts` | One-command build and install. |

The rule: `model` is the only folder the other two depend on. The interface
never calls the engine and the engine never calls the interface — they both
read the same model. That is what lets either side be rewritten without
touching the other.

## Fonts

Two typefaces are built into the plugin, so there is nothing to install.

- **Atkinson Hyperlegible** for every word. It was designed by the Braille
  Institute to make similar-looking letters tell themselves apart — capital I,
  lowercase l and the digit 1 are all clearly different.
- **JetBrains Mono** for every number, so a value does not shuffle sideways as
  it changes.

Both are under the SIL Open Font License. The licences are in `assets/`.
