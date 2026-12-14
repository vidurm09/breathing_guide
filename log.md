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
