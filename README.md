# breathing_guide

A screen-free **ATtiny85 + 12-LED WS2812B ring + potentiometer** ambient breathing pacer designed around the **physiological (cyclic) sigh**.

<img width="311" alt="image" src="https://github.com/user-attachments/assets/2434cb09-0294-4af1-95a8-5861c87d3767" />

## Interactive Web Simulator
Try the live 12-LED simulator (comparing v3 **Lung Bloom** against Original v1, with **Cyclic Sigh**, **Coherent**, and **Box** modes) in [`docs/index.html`](docs/index.html):
- **GitHub Pages**: Enable GitHub Pages from `main` → `/docs` in repository settings to host at `https://vidurm09.github.io/breathing_guide/`.
- **Portfolio Embed**: `docs/index.html` is a single self-contained file with zero external dependencies—drop it into an `<iframe>` or copy it directly onto any static site.

---

## Scientific Backing & Breathing Modes
- **Cyclic Sighing (Default)** — Two consecutive nasal inhales (1st inhale → steady `220 ms` pause → capped `550–850 ms` top-off sniff to re-inflate collapsed alveoli) followed by an extended `1:2` exhale (`5–12 s`, passive-recoil easing) contracting to a warm bottom ember anchor. Backed by **Balban et al. (2023, *Cell Reports Medicine*)**, where 5 minutes/day of cyclic sighing outperformed mindfulness meditation for improving daily mood and lowering resting respiratory rate.
- **Coherent / Resonance Breathing** *(Optional `PB1` button)* — Smooth `4.5–6.5 s` equal inhale/exhale with zero holds (centered on `5.5 s` ≈ `0.1 Hz`), synchronizing respiratory sinus arrhythmia with the arterial baroreflex to maximize HRV (**Lehrer & Gevirtz 2014; Steffen et al. 2017; Zaccaro et al. 2018**).
- **Box Breathing** *(Optional `PB1` button)* — Equal `3–6 s` phases (inhale / hold / exhale / hold) with a subtle hold shimmer.
- **Circadian-Safe Optics** — Default Night Warm palette enforces **`B = 0`** (zero ~460–480 nm melanopsin-triggering blue light) and uses bilateral expansion/contraction so the cue is legible with eyes half-closed or in peripheral vision.
- **5-Minute Auto-Standby** — At 5:00, finishes the active breath, plays two slow dim ember swells, turns off the LEDs, and enters watchdog sleep. Nudge the knob (or press the optional button) to start a fresh session.

---

## Hardware & Wiring Setup

<img width="311" alt="image" src="https://github.com/user-attachments/assets/92e73115-0fe7-4a4c-9330-c24c5e5dc008" />

### Verified Bill of Materials
- **MCU**: ATtiny85 (DIP-8 in an 8-pin DIP socket so it can be popped out for ISP flashing)
- **LED Ring**: Stemedu 12-Bit WS2812B 5050 (`37.0 mm` OD / `23.0 mm` ID)
- **Potentiometer**: Taiss WH148 `10 kΩ` panel-mount (`16 mm` body, `M7` thread, `6 mm` shaft)
- **Perfboard**: `4×6 cm` double-sided FR-4
- **Power**: AEDIKO `1× CR2032` holder with built-in ON/OFF switch (`34.1 × 23.9 × 6.0 mm`) *or* `5 V` USB / `3.7 V` LiPo
- **Recommended Passives**: `330 Ω` series resistor (`PB0 → DI`), `0.1 µF` ceramic decoupling cap (ATtiny85 VCC–GND), `100–470 µF` electrolytic bulk cap (LED Ring VCC–GND)

> **Power & CR2032 Note**: A single 3.0 V CR2032 has high internal resistance (~15–30 Ω) and will sag under 12 WS2812B LEDs at high brightness. Keep the default Night Warm (`B = 0`, low brightness) mode and install the `100–470 µF` bulk cap across VCC–GND. Always use the physical ON/OFF switch when storing the unit (12× WS2812B draw ~10–12 mA quiescent even when black). For brighter desk use or longer runtime, power both the ATtiny85 and LED ring from the same **5 V USB** or **3.7–4.2 V LiPo** rail.

### Programming (Arduino Uno as ISP)
Install Spence Konde's **ATTinyCore** in Arduino IDE (`tinyNeoPixel_Static` is bundled—no extra library install needed).
1. Place a **`10 µF` electrolytic capacitor** between **Arduino Uno `RESET` (+ positive lead) and `GND` (– negative/stripe lead)** after uploading `ArduinoISP`.
2. In Arduino IDE select: **Board: ATtiny25/45/85 (No bootloader)**, **Chip: ATtiny85**, **Clock: 8 MHz (internal)**.
3. Run **`Tools > Burn Bootloader`** once to set the 8 MHz fuses (WS2812 timing fails at the factory 1 MHz clock).
4. Upload [`sigh.ino`](sigh.ino) via **`Sketch > Upload Using Programmer`**.

| Arduino Uno | ATtiny85 |
| :--- | :--- |
| 5V | VCC (Pin 8) |
| GND | GND (Pin 4) |
| 10 | RESET (Pin 1) |
| 11 | PB0 / MOSI (Pin 5) |
| 12 | PB1 / MISO (Pin 6) |
| 13 | PB2 / SCK (Pin 7) |

### Runtime Pinout (`sigh.ino`)
Optional pins (`PB1`, `PB3`) are plug-and-play—the firmware works identically with or without them wired.

| ATtiny85 Pin | Function | Required? | Notes |
| :--- | :--- | :--- | :--- |
| `PB0` (Pin 5) | Light Ring `DI` | **Required** | Connect via **`330 Ω` series resistor** to **`DI` (Data In), NOT `DO`** |
| `PB4 / A2` (Pin 3) | Potentiometer Wiper | **Required** | Maps `2.5–6.0 s` total inhale / `5.0–12.0 s` exhale |
| `PB1` (Pin 6) | Mode / Palette Button | Optional | Momentary switch to `GND` (`INPUT_PULLUP`). Short press: Sigh → Coherent → Box. Long press (`>800 ms`): Night Warm ↔ Desk Teal |
| `PB3` (Pin 2) | Haptic Coin Motor | Optional | ISP-safe pin. Drive a 3 V coin motor via `2N2222` NPN + `1 kΩ` base resistor + `1N4148` flyback diode |

> **LED Ring Orientation & Soldering Check**:
> - Solder the `330 Ω` data wire to **`DI` (Data In)** — soldering to `DO` will leave the ring dark.
> - Default firmware sets `#define BOTTOM_LED 6` (LED 0 at 12 o'clock). If you align the Stemedu ring's solder pads (behind LED 0) with the diffuser's 6 o'clock wire notch, change `#define BOTTOM_LED 0` in [`sigh.ino`](sigh.ino) so the Lung Bloom rises upward.

### Wiring Diagram (DIP-8 Top View)
```text
                         ATtiny85 (in 8-pin DIP socket)
                           ┌─────────∪─────────┐
              (NC) RESET ──┤1 PB5        VCC 8├── +3V/5V (CR2032 Red / USB +5V)
  [Optional] Haptic Base ──┤2 PB3        PB2 7├── (NC — leave free for ISP SCK)
    WH148 Pot Mid (Lug 2)──┤3 PB4/A2     PB1 6├── [Optional] Tactile Button ── GND
       GND (CR2032 Black)──┤4 GND        PB0 5├── 330 Ω Resistor ──► LED Ring DI
                           └───────────────────┘

  Power Rail Passives:
    • 0.1 µF ceramic cap:      directly across ATtiny85 Pin 8 (VCC) and Pin 4 (GND)
    • 100–470 µF electrolytic: across LED Ring VCC (+) and GND (– stripe); bend flat if placed under the ring

  Taiss WH148 Potentiometer (looking at shaft, lugs pointing DOWN):
    • Lug 1 (Left)   ──► GND
    • Lug 2 (Middle) ──► ATtiny85 Pin 3 (PB4 / A2)
    • Lug 3 (Right)  ──► VCC   (clockwise = slower/deeper breaths; swap Lug 1 & 3 to reverse)
    • Mounting: Push M7 bushing through the 7.3 mm side hole in case_top (anti-rotation tab at 9 o'clock
      so lugs point down), tighten the included washer + M7 nut outside, and press on the included 6 mm knob.

  [Optional] PB3 Haptic Coin Motor Driver (verify E-B-C vs C-B-E pinout on 2N2222 vs P2N2222A!):
    PB3 (Pin 2) ── 1 kΩ ──► 2N2222 Base (B)
    2N2222 Emitter (E)  ──► GND
    2N2222 Collector (C)──► Coin Motor (-) & 1N4148 Anode
    VCC                 ──► Coin Motor (+) & 1N4148 Cathode (stripe toward VCC)
```

### Live AVR Circuit Simulation (Wokwi)
[`diagram.json`](diagram.json) and [`wokwi.toml`](wokwi.toml) provide a ready-to-run virtual ATtiny85 circuit:
- **In-browser (free)**: Open https://wokwi.com/projects/new/attiny85, paste `diagram.json` and `sigh.ino`, add **Adafruit NeoPixel** in Library Manager (`sigh.ino` auto-selects it when not compiling under ATTinyCore), and press **Play**.
- **VS Code Wokwi extension**: Compile `build/sigh.ino.hex` with `arduino-cli compile --fqbn ATTinyCore:avr:attinyx5:chip=85,clock=8internal --output-dir build sigh.ino` and run `Wokwi: Start Simulator`.

---

## 3D-Printable White PLA Diffuser & Optional Case (`enclosure.scad`)
[`enclosure.scad`](enclosure.scad) is a single parametric OpenSCAD file containing both a **standalone diffuser cap** (works directly on the bare Stemedu ring) and an **optional 2-piece drop-in case** sized to your `4×6 cm` perfboard, WH148 pot, and AEDIKO CR2032 holder.

Set `part` at the top of [`enclosure.scad`](enclosure.scad) and export each STL:
- `part = "diffuser"` — Standalone white PLA cap (`1.0 mm` optical face, `8.0 mm` air gap, bottom wire notch, crush-rib press fit).
- `part = "case_top"` — Optional upper shell with drop-in diffuser socket (`2.5 mm` proud halo reveal + traps side light bleed), `M7` WH148 pot mount, and rear USB U-slot.
- `part = "case_base"` — Optional base tray with `4×6 cm` perfboard standoffs, AEDIKO CR2032 pocket + bottom switch cutout, and optional `10.5 mm` coin motor pocket. Set `tilt_angle = 25` to also generate an angled desk wedge.
- `part = "assembly"` — Upright assembled preview.

### Print Settings (Prusa MK4S & Budget FDM)
- **Orientation**: All parts render auto-oriented flat on `Z = 0` for **zero supports**.
- **Diffuser**: **White PLA**, `0.20 mm` layer height, **100% monotonic rectilinear infill** on the `1.0 mm` top face (avoid concentric infill).
- **Tolerance**: Defaults to forgiving `fdm_tol = 0.25` mm with crush ribs + lead-in chamfers (works on budget printers out of the box; tighten to `0.20` mm on a tuned Prusa MK4S if desired).
