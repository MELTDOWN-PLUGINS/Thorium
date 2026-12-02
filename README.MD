# Thorium (`ThoriumTrigger` & `ThoriumShaper`) by Meltdown

**Sample-accurate, click-free MIDI-triggered envelope shaper for standalone Akai MPC hardware — engineered for fast, transparent kick-driven volume shaping.**

---

## Why Thorium?

**Additional performance-driven functionality for standalone MPC.**

While Thorium is not a traditional audio-driven sidechain compressor, it achieves the same musical result — and when dialed in carefully, is virtually indistinguishable from classic sidechain compression — through a faster, cleaner, and far more efficient approach.

Traditional audio sidechaining on standalone MPC (such as *Mother Ducker*) requires sacrificing audio sends and return tracks, adds extra CPU overhead, and often responds too slowly for tight, modern kick transients. Meanwhile, LFO-based duckers cannot follow irregular MIDI rhythms or rapid fills. **Thorium** solves this by splitting trigger detection and gain envelope shaping into two ultra-lightweight native plugins that communicate internally over **8 lock-free, sample-accurate trigger buses** — keeping all your audio routing completely free.

- **Hardware-tested on MPC Live (ARM64):** Verified running **12+ simultaneous instances** (8 submixes + 4 return buses) with negligible CPU load.
- **Full ARM64 & ARM32 compatibility:** Built and validated for both modern ARM64 MPC units (Live / Live II / Live III / One / One+ / Key 61 / X / X SE) and legacy ARM32 hardware.
- **Zero external dependencies:** Runs 100% natively on MPC OS 3.10.1+ with no extra libraries required.

---

## End-to-End MPC Workflow

1. **Source Tracks (Drumkits):** Start with one or more drum tracks (for example, two Drumkits spanning banks A–H containing various kicks and percussion).
2. **MIDI Routing (`ThoriumTrigger`):** Load **`ThoriumTrigger`** on a dedicated Plugin Track. In **Track View**, route the MIDI output of your kick/percussion tracks to `ThoriumTrigger`, select the target **Trigger Bus** (`Bus 1 – Bus 8`), and verify incoming hits on the live **Midi Trigger** meter.

![ThoriumTrigger Track View Routing](1%20ThoriumTrigger%20routing%20with%202%20kick%20tracks.jpg)
![ThoriumTrigger UI](2%20ThoriumTrigger%20routing%20overview.jpg)

3. **Target Tracks (`ThoriumShaper`):** Insert **`ThoriumShaper`** on every track or bus you want to shape (such as **8 Submixes and 4 Return buses**).

![ThoriumShaper Mixer Overview](3%20ThoriumShaper%20mixer%20application%20overview.jpg)

4. **Configure Routing, Presets & Envelope:**
   - Open **Tab 2 (`INPUT/TRIG`)** first to assign your trigger bus (`Input 1` / `Input 2`), `Vel Sens`, and `Trig Acum`.
   - Select one of the **7 built-in factory presets** as a fast starting point.
   - Switch to **Tab 1 (`MAIN`)** to fine-tune the curve (`Shape`, `Depth`, `Rel Slope`), timing (`Attack`, `Hold`, `Release`), and output (`Mix`, `Gain`), using the real-time dBFS **Meters** for visual feedback.

![ThoriumShaper MAIN Tab](4%20ThoriumShaper%20MAIN%20overview.jpg)
![ThoriumShaper INPUT/TRIG Tab](5%20ThoriumShaper%20INPUT%20TRIG%20overview.jpg)

---

## Key Features (v1.1.0)

- **Flexible MIDI Bridge Architecture (`ThoriumTrigger`):** `ThoriumTrigger` can either generate triggers directly on its own track or act as a central bridge via MPC's **Track View** window — allowing any track (full track or specific note range) to be MIDI-linked to trigger your ducked tracks.
- **One Trigger, Many Independent Shapers:** A single `ThoriumTrigger` broadcasting on just one internal bus (e.g., `Bus 1`) can smoothly drive many `ThoriumShaper` instances simultaneously, each running its own independent envelope, curve, and depth settings.
- **8 Internal Buses & Dual Trigger Channels (`Trigger 1` & `Trigger 2`):** Each `ThoriumShaper` listens to two independent trigger channels (`Input 1` and `Input 2`), each with its own `Vel Sens`, `Trig Acum`, and live `Midi Trig` meter. Combining all 8 buses with dual triggers makes it easy to vary, layer, or switch trigger sources throughout an arrangement for dynamic, musical results. *(If both channels fire on the exact same sample, **`Trigger 1` takes strict priority**.)*
- **Per-Channel Trigger Accumulation (`Trig Acum` `0%` – `100%`):**
  - At **`0%`**, every note in a rapid `1/32` or `1/64` roll resets to neutral and ducks to the exact same consistent depth.
  - At **`100%`**, rapid consecutive triggers accumulate deeper into the envelope for dramatic roll build-ups.
- **6 Musical Envelope Shapes + Bipolar `Rel Slope` (`-100%` to `+100%`):**
  - `Tight Sub` — Steep concave recovery for clean sub-bass separation.
  - `Classic Pump` — Smooth rounded pumping curve.
  - `S-Curve` — Symmetrical S-transition for pads and harmonic beds.
  - `Punch Dip` — Ultra-fast needle dip (`0.3x` Hold, `0.45x` Release) to let kick transients punch through.
  - `Gate Block` — Extended hold (`1.8x` Hold) for rhythmic gated effects.
  - `Linear` — Straight linear recovery ramp.
- **7 Built-in Factory Presets (Starting Templates):**
  - `01 Kick Punch Priority`
  - `02 Kick Sub Preserver`
  - `03 Kick & Bass Separator`
  - `04 Kick Crunch/Tail Shaper`
  - `05 Punch Priority Lead`
  - `06 Punch Priority Pads/Chords`
  - `07 Punch Priority Drums/Perc`
- **Custom 2-Tab Touchscreen UI (`MAIN` & `INPUT/TRIG`):** Aligned with hardware Q-Link banks and real-time dBFS metering.
## Parameters & Controls

### `ThoriumTrigger` (`MAIN`)

| Section | Control | Range / Options | Description |
| :--- | :--- | :--- | :--- |
| **TRIGGER ROUTING** | `Active` | `Off` / `On` | Enables or bypasses 
| MIDI trigger broadcasting | **TRIGGER ROUTING** | `Trigger Bus` | `Bus 
| 1` – `Bus 8` | Target internal trigger bus | **TRIGGER ROUTING** | 
| `Midi Trigger` | `0%` – `100%` | Live incoming MIDI velocity pulse 
| meter |

### `ThoriumShaper` — Tab 1: `MAIN`

| Section | Control | Range / Options | Description |
| :--- | :--- | :--- | :--- |
| **SHAPING** | `Shape` | 6 curves | Selects the base ducking contour |
| **SHAPING** | `Depth` | `0%` – `100%` | Maximum attenuation depth |
| **SHAPING** | `Rel Slope` | `-100%` – `+100%` | Bipolar curve tension 
| (concave to convex) |
| **ENVELOPE** | `Attack` | `0.5 ms` – `100.0 ms` | Click-free ducking 
| onset time |
| **ENVELOPE** | `Hold` | `0 ms` – `300 ms` | Floor hold duration before 
| recovery |
| **ENVELOPE** | `Release` | `10 ms` – `1000 ms` | Recovery duration |
| **OUTPUT** | `Mix` | `0%` – `100%` | Dry/Wet parallel ducking blend |
| **OUTPUT** | `Gain` | `-12.0 dB` – `+12.0 dB` | Post-ducking makeup 
| gain |
| **METERS** | `Input` | `-60.0 dB` – `0.0 dB` | Peak input level |
| **METERS** | `Reduction` | `0.0 dB` – `-40.0 dB` | Real-time gain 
| reduction meter |
| **METERS** | `Output` | `-60.0 dB` – `0.0 dB` | Peak output level |

### `ThoriumShaper` — Tab 2: `INPUT/TRIG`

| Channel | Control | Range / Options | Description |
| :--- | :--- | :--- | :--- |
| **TRIGGER 1** | `Input 1` | `Off`, `Bus 1` – `Bus 8` | Primary trigger 
| bus source (takes priority) | **TRIGGER 1** | `Vel Sens 1` | `0%` – 
| `100%` | Scales ducking depth by incoming velocity | **TRIGGER 1** | 
| `Trig Acum 1` | `0%` – `100%` | Controls envelope accumulation on 
| rapid rolls | **TRIGGER 1** | `Midi Trig 1` | `0%` – `100%` | Live 
| incoming trigger pulse meter | **TRIGGER 2** | `Input 2` | `Off`, `Bus 
| 1` – `Bus 8` | Secondary trigger bus source | **TRIGGER 2** | `Vel 
| Sens 2` | `0%` – `100%` | Scales ducking depth by incoming velocity | 
| **TRIGGER 2** | `Trig Acum 2` | `0%` – `100%` | Controls envelope 
| accumulation on rapid rolls | **TRIGGER 2** | `Midi Trig 2` | `0%` – 
| `100%` | Live incoming trigger pulse meter |

---

## Installation on Standalone MPC (MPC OS 3.10.1+)

1. Download `thoriumtrigger-1.1.0-mpc.zip` and `thoriumshaper-1.1.0-mpc.zip` from the [Releases](../../releases) page.
2. Unzip both archives into a folder named **`VST2 Plugins`** at the root of your SD card, USB drive, or internal MPC drive (`mpc/user/VST2 Plugins/`):
   - `Meltdown - VST - ThoriumTrigger/`
   - `Meltdown - VST - ThoriumShaper/`
3. On your MPC, go to **Preferences > Enhancements (Beta)** and enable both:
   - **Enable Enhancements**
   - **External Plugin Support**
4. Restart your MPC hardware. Both plugins will appear under **External Plugins** (`Meltdown`).
5. Load **`ThoriumTrigger`** on a Plugin Track and route your Kick/Percussion MIDI tracks to it, then insert **`ThoriumShaper`** on your Bass, Synth, or Reverb submixes.

---

## License

Released under the [MIT License](LICENSE).
