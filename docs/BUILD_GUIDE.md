# Breathing Guide v3 — Scratch-to-Prototype Build & Wiring Guide

A complete bench-ready reference for wiring, programming, and testing [`vidurm09/breathing_guide`](../README.md) ([`sigh.ino`](../sigh.ino), [`enclosure.scad`](../enclosure.scad)).

---

## Phase 0: Parts Checklist

- [ ] **Arduino Uno** + USB cable *(for ISP programming & initial 5 V testing)*
- [ ] **ATtiny85** (DIP-8) + **8-pin DIP socket**
- [ ] **Stemedu 12-Bit WS2812B LED Ring** (`37 mm` OD)
- [ ] **Taiss WH148 `10 kΩ` (`B10K`) Potentiometer** + washer, M7 nut, and `6 mm` knob
- [ ] **Passives**:
  - `1× 10 µF` electrolytic capacitor *(Uno ISP anti-reset)*
  - `1× 330 Ω` resistor *(LED data line)*
  - `1× 0.1 µF` (`104`) ceramic capacitor *(ATtiny85 decoupling)*
  - `1× 100–470 µF` electrolytic capacitor *(LED power rail smoothing)*
- [ ] **Breadboard + jumpers** *(for initial test)* and/or **`4×6 cm` perfboard**
- [ ] **Power**: `5 V` USB / `3× AAA` / `3.7 V` LiPo, or **`1× CR2032` holder w/ ON/OFF switch**

> **Tip (DIP-8 Pin Numbering)**: Hold the ATtiny85 with the small notch/dot at the top and count **counter-clockwise**: Pin 1 is top-left (`PB5/RST`), Pin 4 is bottom-left (`GND`), Pin 5 is bottom-right (`PB0`), and Pin 8 is top-right (`VCC`).

---

## Phase 1 & 2: ISP Programming Wiring & Flashing

![Diagram 1: Arduino Uno (ArduinoISP) to ATtiny85 Programming Schematic](schematics/schematic_isp.png)

### Flashing Checklist
1. [ ] In Arduino IDE **Settings → Additional Boards Manager URLs**, add `http://drazzy.com/package_drazzy.com_index.json`.
2. [ ] In **Tools → Board → Boards Manager**, install **ATTinyCore** (by Spence Konde — bundles `tinyNeoPixel_Static`).
3. [ ] With nothing wired to the Uno, select **Board: Arduino Uno**, open **File → Examples → 11.ArduinoISP → ArduinoISP**, and click **Upload**.
4. [ ] Unplug Uno, add the **`10 µF` electrolytic cap** (`+` long leg to Uno `RESET`, `–` stripe leg to Uno `GND`), and wire the 6 jumpers shown in **Diagram 1**.
5. [ ] Plug Uno back in, open [`sigh.ino`](../sigh.ino), and select:
   - **Board**: `ATTinyCore → ATtiny25/45/85 (No bootloader)`
   - **Chip**: `ATtiny85`
   - **Clock Source**: `8 MHz (internal)`
   - **Programmer**: `Arduino as ISP`
6. [ ] Click **`Tools → Burn Bootloader`** **once** (sets the 8 MHz internal fuses; required for WS2812 timing).
7. [ ] Click **`Sketch → Upload Using Programmer`** and confirm `avrdude done. Thank you.`

---

## Phase 3: Core Runtime Prototype Wiring

Unplug the Uno and remove the 4 programming signal wires (`D10, D11, D12, D13`). Wire the core circuit below (test on `5 V` from Uno first, then switch to your chosen battery/USB power).

![Diagram 2: Breathing Guide v3 Core Runtime Schematic](schematics/schematic_core.png)

> **Two Most Common Builder Traps**:
> 1. Solder the `330 Ω` data wire to **`DI` (Data In)** on the Stemedu ring—soldering to `DO` leaves the ring dark.
> 2. Default firmware uses `#define BOTTOM_LED 6` (LED 0 at 12 o'clock). If you align the ring's solder pads (behind LED 0) with the diffuser's 6 o'clock wire notch, change `#define BOTTOM_LED 0` in [`sigh.ino`](../sigh.ino) and re-upload so the Lung Bloom rises upward.

---

## Phase 4: Optional Add-Ons (Zero Code Changes Needed)

The firmware supports both add-ons out of the box—wire either, both, or neither.

![Diagram 3: Optional PB1 Mode Button and PB3 Haptic Coin Motor Driver Schematic](schematics/schematic_optional.png)

- **`PB1` Short Press**: Cycles **Cyclic Sigh → Coherent (`5.5 s`) → Box**.
- **`PB1` Long Press (`>0.8 s`)**: Toggles **Night Warm (`B = 0`) ↔ Desk Teal**.
- **`PB3` Haptic Pulse**: Fires a crisp `80 ms` pulse on inhale, top-off, and exhale transitions.

---

## Phase 5: First Power-On Smoke Test, Battery Life & Troubleshooting

- [ ] **1. Power on (`5 V` first)**: Within ~1 s, the ring smoothly blooms bilaterally upward from the bottom LED in warm amber-gold, pauses `0.22 s`, crests brighter for the top-off sniff, and contracts cleanly down to the bottom ember anchor.
- [ ] **2. Potentiometer test**: Turning the WH148 knob immediately shows a smooth gold preview arc, then resumes breathing `0.7 s` after stopping. Clockwise = slower/deeper breaths (`2.5–6.0 s` in / `5.0–12.0 s` out).
- [ ] **3. Battery / CR2032 test**: Always flip the physical power switch OFF when storing (12× WS2812Bs draw `~10–12 mA` quiescent even when dark).
- [ ] **4. 5-Minute standby test**: After 5 minutes, the ring finishes the active breath, plays two slow dim ember swells, turns off, and wakes when you nudge the knob (or press `PB1`).
- [ ] **5. 3D-Printed Diffuser / Case**: Slice [`stl/diffuser.stl`](../stl/diffuser.stl) in **white PLA** (`0.20 mm` layers, **100% monotonic** infill, zero supports) and press-fit directly onto the Stemedu ring—or also print [`stl/case_top.stl`](../stl/case_top.stl) and [`stl/case_base.stl`](../stl/case_base.stl) (bend the `100–470 µF` cap 90° flat on the `4×6 cm` perfboard so it clears the diffuser sleeve).

### Expected Battery Life (Night Warm `B = 0`, ~35–40 mA Avg Active)

| Power Source | Active Runtime (Switch OFF Between Uses) | 5-Min Daily Sessions | If Left ON in Standby |
| :--- | :--- | :--- | :--- |
| **1× CR2032** (`3.0 V`) | ~1 – 1.5 hrs *(drop `BRIGHTNESS_NIGHT` to `28` if flickering)* | ~12 – 18 sessions | < 1 day (~12–18 hrs) |
| **3× AAA Alkaline** (`4.5 V`) | ~25 – 30 hrs | ~300+ sessions (~10 mos) | ~3.5 days |
| **500 mAh LiPo** (`3.7 V`) | ~12 – 15 hrs | ~150+ sessions (~5 mos) | ~1.5 days |
| **5 V USB** | Unlimited | Unlimited | Unlimited |

### Troubleshooting

| Symptom | Most Likely Cause & Fix |
| :--- | :--- |
| Ring stays completely dark | Wired to `DO` instead of `DI`, swapped `5V`/`GND`, or forgot **`Tools → Burn Bootloader`** at **8 MHz internal**. |
| Bloom rises upside-down | Rotate ring 180° (LED 0 at 12 o'clock) or set `#define BOTTOM_LED 0` in [`sigh.ino`](../sigh.ino). |
| Dial turns backwards | Swap WH148 Lug 1 (`GND`) and Lug 3 (`+V`). |
| Flickers or resets on CR2032 | Weak coin cell or missing `100–470 µF` cap across VCC–GND; lower `BRIGHTNESS_NIGHT` to `28` or switch to `5 V` USB / `3×AAA` / LiPo. |
