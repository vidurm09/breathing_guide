# Project Log
## 1/7/25
* Uploaded Blink to ATTiny85 using https://www.instructables.com/How-to-Program-an-Attiny85-From-an-Arduino-Uno/
* This suggests using another capacitor to enhance stability of ATTiny https://forum.arduino.cc/t/using-arduino-uno-to-program-attiny85-20pu-without-capacitor/573068/2
* Use `Sketch > Upload Using Programmer` to upload program to ATTiny https://forum.arduino.cc/t/uploading-to-attiny85-gives-error-a-programmer-is-required-to-upload/1065582/3
* Works on 3.3V
* TODO: Control light!

## 12/13/26
* Full design, physiology, firmware, and industrial-design review & v3 overhaul performed using **Antigravity** (Google DeepMind agentic coding harness) with **Gemini** (including specialized Embedded/EE, Breathwork/Circadian Science, and Industrial/FDM UX review subagents).
* **Firmware (`sigh.ino`)**:
  * Migrated from `FastLED` to `tinyNeoPixel_Static` (bundled in ATTinyCore) for comfortable ATtiny85 8 KB flash headroom; eliminated all `float`/`double` math and blocking `delay()` calls in favor of a 30 FPS non-blocking integer state machine.
  * Fixed potentiometer bugs (initialized `potValue` at boot, added EMA smoothing + hysteresis deadband, replaced 2 s white-LED freeze with a 700 ms live preview arc, moved ADC read before `show()`).
  * Upgraded cyclic sigh timing to `2.5–6.0 s` total inhale (steady `220 ms` pause + capped `550–850 ms` top-off) / `5.0–12.0 s` passive-recoil exhale contracting to a visible bottom 6 o'clock ember anchor, with strict `B = 0` Warm Night palette + gamma ~2.2 LUT.
  * Added graceful 5-minute session fade-out (Balban et al. 2023) into hardened watchdog low-power sleep (wakes on knob turn or optional button), plus plug-and-play optional `PB1` button (Cyclic Sigh / Coherent / Box + Night/Desk palette) and ISP-safe `PB3` haptic pulse output.
* **3D-Printable Diffuser & Optional Case (`enclosure.scad`)**:
  * Created unified parametric OpenSCAD file sized to verified parts (Stemedu `37 mm` 12-LED ring, Taiss WH148 pot, Rindion `4×6 cm` perfboard, Eowpower 8-pin DIP socket, AEDIKO `1× CR2032` switch holder) with a standalone white PLA diffuser that also drops cleanly into the optional case.
* **Interactive Web Simulator (`docs/index.html`)**:
  * Added a zero-dependency GitHub Pages / portfolio-ready 12-LED ring simulator comparing Original v1 vs v3 Lung Bloom across all three breathing modes.

## 12/16/26
* Full CAD/DFM, mesh/tolerance, and SPICE power-rail review performed using **Antigravity** with the **GemCAD** CAD & Simulation plugin (`/gemcad-opensource`, `/gemcad-spice-power`), **OpenSCAD 2021.01**, **Ngspice 41**, **Trimesh 5.1.1 / Manifold3D 3.5.4 / SciPy**, and the interactive **GemCAD 3D Viewport**.
* **Mechanical & FDM DFM (`enclosure.scad`, `stl/`)**:
  * Restored true `0.10 mm` radial crush-rib interference on the `case_base` stepped press-fit lip (was `0.00 mm` due to offset cancellation).
  * Fixed detached front catch lip on `desk_tilt_wedge` (`tilt_angle = 25`) by overlapping `1.0 mm` into the wedge body for a clean manifold union.
  * Parameterized `4×6 cm` perfboard M2 hole inset (`pcb_hole_inset = 2.0`, `36 × 56 mm` pitch) with `1.7 mm` chamfered pins and shifted `pcb_y_center = 8.0` (`-2 mm`) to widen the rear USB cable bend corridor (`0.95 mm` → `2.95 mm`).
  * Narrowed/clamped the AEDIKO CR2032 bottom slide-switch cutout (`14 × 10 mm`) clear of the `+X` battery retention rail, and defaulted `add_btn_hole = false` / `add_motor_pkt = false` for the zero-extra-parts Iteration 1 build.
  * Regenerated and verified watertight, 2-manifold `stl/diffuser.stl`, `stl/case_top.stl`, and `stl/case_base.stl`.
* **SPICE Power Simulation & Firmware (`sigh.ino`)**:
  * Simulated 3.0 V CR2032 (`15–45 Ω` ESR, `100 µF` vs. `470 µF`) and 5.0 V USB transient rails in Ngspice 41; deferred the PB3 haptic coin motor (and 5 V series dropper / MOSFET driver) to Iteration 2 so Iteration 1 builds with zero new parts.
  * Lowered `BRIGHTNESS_NIGHT` from `56` → `32` for CR2032 stability (verified `2.39 V` fresh / `2.16 V` typical without haptic; use `1.8 V` BOD fuse), increased standby rail-rebound settle delay to `100 ms` for `470 µF` bulk caps, enabled `INPUT_PULLUP` on unused `PB2`, and powered down unused USI (`PRR |= (1 << PRUSI)`).
