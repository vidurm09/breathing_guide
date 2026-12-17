// Breathing Guide v3 — ATtiny85 (8 MHz Internal) + 12-LED WS2812B Ring
// Core library: tinyNeoPixel_Static (auto-selected on ATTinyCore) or Adafruit_NeoPixel (Wokwi)
//
// Wiring (Required):
//   PB0 (Pin 5) -> 330 ohm resistor -> WS2812B Ring DI (NOT DO!)
//   PB4 / A2 (Pin 3) -> Potentiometer wiper (10k WH148 between VCC and GND)
//
// Wiring (100% Optional — works identically with or without these connected):
//   PB1 (Pin 6) -> Momentary tactile button to GND (INPUT_PULLUP)
//                  Short press: Cycle mode (Cyclic Sigh -> Coherent -> Box)
//                  Long press (>800ms): Toggle Night Warm (B=0) / Desk Teal
//   PB3 (Pin 2) -> Optional 3V coin vibration motor driver (2N2222 + 1k + 1N4148)
//                  (Uses PB3 instead of PB2 to avoid ISP SCK flashing conflicts)

#if defined(ARDUINO_AVR_ATTINYX5)
  #include <tinyNeoPixel_Static.h>
  #define USE_TINY_NEOPIXEL 1
#else
  #include <Adafruit_NeoPixel.h>
  #define USE_TINY_NEOPIXEL 0
#endif
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>

// --- Pin & Hardware Config ---
#define NUM_LEDS        12
#define LED_PIN         0     // PB0 (Physical Pin 5)
#define BUTTON_PIN      1     // PB1 (Physical Pin 6) - optional tactile button to GND
#define HAPTIC_PIN      3     // PB3 (Physical Pin 2) - optional coin motor driver (ISP-safe)
#define POT_PIN         A2    // PB4 (Physical Pin 3) - potentiometer wiper

// Orientation: LED 6 is bottom (6 o'clock anchor); LED 0 is top (12 o'clock).
// If you align the Stemedu ring's DI solder pads (behind LED 0) with the 6 o'clock notch, set BOTTOM_LED to 0.
#define BOTTOM_LED      6

// --- Timing & Behavior Config ---
#define FRAME_MS           33UL       // ~30 FPS (halves cli() time, smoother ADC)
#define SESSION_MS         300000UL   // 5-minute protocol (Balban et al. 2023)
#define POT_DEADBAND       12         // Hysteresis counts while active
#define WAKE_POT_DELTA     28         // Generous delta to prevent rail-bounce false wake
#define POT_PREVIEW_MS     700        // Live arc preview duration after knob stops
#define HAPTIC_PULSE_MS    80         // Crisp digital pulse to overcome ERM stiction
#define LONG_PRESS_MS      800        // Button hold time to toggle Night/Desk palette
#define BTN_LOCKOUT_MS     50         // Post-release debounce lockout
#define BRIGHTNESS_NIGHT   32         // Warm B=0 default (CR2032-friendly w/ 1.8V BOD; raise to 56 on 5V USB)
#define BRIGHTNESS_DESK    128        // Desk Teal mode (higher contrast for bright rooms)

// --- LED Buffer & Driver ---
#if USE_TINY_NEOPIXEL
  byte ledBuf[NUM_LEDS * 3];
  tinyNeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB, ledBuf);
  #define STRIP_INIT() pinMode(LED_PIN, OUTPUT)
#else
  Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
  #define STRIP_INIT() strip.begin()
#endif

// --- True Gamma 2.2 Lookup Table: round(255 * (min(8*i, 255) / 255)^2.2) ---
const uint8_t GAMMA_LUT[33] PROGMEM = {
    0,   0,   1,   1,   3,   4,   6,   9,
   12,  15,  19,  24,  29,  35,  41,  48,
   55,  63,  71,  81,  90, 101, 112, 123,
  136, 148, 162, 176, 191, 207, 223, 240, 255
};

// Quarter-sine ease-out LUT (0..255 -> 0..255), 17 entries (steps of 16)
const uint8_t EASE_OUT_SINE[17] PROGMEM = {
    0,  25,  50,  74,  98, 120, 142, 162,
  180, 197, 212, 225, 236, 244, 250, 254, 255
};

// Passive-recoil exhale LUT: 1 - (1 - t)^1.6 (0..255 -> 0..255), 17 entries
const uint8_t EASE_OUT_RECOIL[17] PROGMEM = {
    0,  25,  49,  72,  94, 115, 135, 154,
  172, 189, 204, 218, 230, 240, 248, 253, 255
};

// --- Modes & State ---
enum BreathMode : uint8_t {
  MODE_SIGH     = 0,  // Default: Physiological / Cyclic Sigh (1:2 ratio)
  MODE_COHERENT = 1,  // Coherent / Resonance Breathing (4.5-6.5s 1:1, no holds)
  MODE_BOX      = 2   // Box Breathing (3.0-6.0s 1:1:1:1 with gentle hold shimmer)
};

static uint8_t  currentMode      = MODE_SIGH;
static bool     deskPalette      = false;   // false = Night Warm (strict B=0), true = Desk Teal
static uint16_t smoothedPot      = 512;
static uint16_t committedPot     = 512;
static uint16_t previewRemMs     = 0;

static uint32_t lastFrameMs      = 0;
static uint32_t cycleElapsedMs   = 0;
static uint32_t sessionStartMs   = 0;
static bool     sessionArmed     = false;   // True once 5:00 reached; finishes active breath first

// Button debounce & press tracking
static bool     btnLastState     = HIGH;
static uint32_t btnDownMs        = 0;
static uint32_t btnLockoutUntil  = 0;
static bool     btnLongHandled   = false;

// Haptic pulse tracking
static uint8_t  lastPhaseId      = 255;
static uint16_t hapticRemMs      = 0;

// Wake flags set by ISRs
volatile bool wdtFired = false;
volatile bool btnWoke  = false;

ISR(WDT_vect) {
  wdtFired = true;
}

ISR(PCINT0_vect) {
#if defined(__AVR_ATtiny85__)
  if (!(PINB & (1 << PB1))) {
    btnWoke = true;
  }
#else
  if (digitalRead(BUTTON_PIN) == LOW) {
    btnWoke = true;
  }
#endif
}

// --- Integer Math Helpers (Zero Float, Exact Endpoints) ---
static inline uint8_t scale8(uint8_t v, uint8_t s) {
  return ((uint16_t)v * ((uint16_t)s + 1U)) >> 8;
}

static inline uint8_t lerp8(uint8_t a, uint8_t b, uint8_t t) {
  return (b >= a) ? (a + scale8(b - a, t)) : (a - scale8(a - b, t));
}

static uint8_t lut17(const uint8_t *tbl, uint8_t x) {
  if (x == 255) return pgm_read_byte(&tbl[16]);
  uint8_t idx = x >> 4;
  uint8_t frac = x & 0x0F;
  uint8_t a = pgm_read_byte(&tbl[idx]);
  uint8_t b = pgm_read_byte(&tbl[idx + 1]);
  return a + (((int16_t)(b - a) * frac) >> 4);
}

static uint8_t applyGamma(uint8_t v) {
  if (v == 0) return 0;
  if (v == 255) return 255;
  uint8_t idx = v >> 3;
  uint8_t frac = v & 0x07;
  uint8_t a = pgm_read_byte(&GAMMA_LUT[idx]);
  uint8_t b = pgm_read_byte(&GAMMA_LUT[idx + 1]);
  return a + (((int16_t)(b - a) * frac) >> 3);
}

static void triggerHaptic(uint16_t ms) {
  hapticRemMs = ms;
  digitalWrite(HAPTIC_PIN, HIGH);
}

static void stopHaptic() {
  hapticRemMs = 0;
  digitalWrite(HAPTIC_PIN, LOW);
}

static uint8_t scaleGamma(uint8_t c, uint8_t masterBright, bool keepFloor) {
  if (c == 0) return 0;
  uint8_t out = scale8(applyGamma(c), masterBright);
  return (keepFloor && out == 0) ? 1 : out;
}

static void setPixelScaled(uint8_t idx, uint8_t r, uint8_t g, uint8_t b, uint8_t masterBright) {
  // Keep 1-step visibility floor on Red (dominant warm channel) so feathered edges don't shift yellow-green
  uint8_t sr = scaleGamma(r, masterBright, r >= g);
  uint8_t sg = scaleGamma(g, masterBright, g > r);
  uint8_t sb = deskPalette ? scaleGamma(b, masterBright, false) : 0; // Strict B=0 in Night Warm
  strip.setPixelColor(idx, sr, sg, sb);
}

static void clearRing() {
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, 0, 0, 0);
  }
  strip.show();
}

// Render bilateral "Lung Bloom" symmetrically upward from BOTTOM_LED (6 o'clock)
// bloom: 0..255 (spatial reach from bottom to top; 255 reaches full 100% on LED 0)
// lum:   0..255 (overall brightness envelope)
static void renderBilateral(uint8_t bloom, uint8_t lum, uint8_t r, uint8_t g, uint8_t b) {
  uint8_t master = deskPalette ? BRIGHTNESS_DESK : BRIGHTNESS_NIGHT;
  // reach in Q4 fixed point: 0..104 so at bloom=255, top LED (d=6 -> 96) has diffQ4 = 104 - 96 + 9 = 17 -> full 255
  uint16_t reachQ4 = ((uint16_t)bloom * 104U) >> 8;

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    uint8_t d = (i >= BOTTOM_LED) ? (i - BOTTOM_LED) : (BOTTOM_LED - i);
    if (d > 6) d = 12 - d; // 0 at bottom (LED 6) .. 6 at top (LED 0)

    // Smooth sub-LED feathering (+9/16 = +0.56 LEDs so bottom anchor stays softly lit)
    int16_t diffQ4 = (int16_t)reachQ4 - ((int16_t)d << 4) + 9;
    uint8_t spatial;
    if (diffQ4 <= 0) {
      spatial = 0;
    } else if (diffQ4 >= 16) {
      spatial = 255;
    } else {
      spatial = (uint8_t)(diffQ4 << 4);
    }

    uint8_t m = scale8(spatial, lum);
    setPixelScaled(i, scale8(r, m), scale8(g, m), scale8(b, m), master);
  }
}

// --- Watchdog Standby Sleep (After 5-Minute Session) ---
// Returns true if completed normally (enter sleep), false if user cancelled via button/pot.
static bool playCompletionFade() {
  stopHaptic();
  uint16_t startPot = committedPot;

  // Two slow, non-startling dim ember swells (~1.8s each) fading to black
  for (uint8_t swell = 0; swell < 2; swell++) {
    for (uint8_t step = 0; step < 54; step++) {
      // Allow immediate cancel via button or knob movement
      if (digitalRead(BUTTON_PIN) == LOW) {
        return false;
      }
      uint16_t curPot = analogRead(POT_PIN);
      int16_t d = (int16_t)curPot - (int16_t)startPot;
      if (d < 0) d = -d;
      if (d >= POT_DEADBAND * 2) {
        smoothedPot = curPot;
        committedPot = curPot;
        return false;
      }

      uint8_t t = (step < 27) ? (step * 9) : ((53 - step) * 9);
      uint8_t lum = scale8(lut17(EASE_OUT_SINE, t), (swell == 0) ? 140 : 95);
      renderBilateral(180, lum, 210, 48, 0);
      strip.show();
      delay(33);
    }
  }
  clearRing();
  return true;
}

static void enterStandbySleep() {
  stopHaptic();
  clearRing();

  // Wait 100ms for power rail (up to 470uF on CR2032) to rebound after LEDs turn off before capturing wake reference
  delay(100);
  (void)analogRead(POT_PIN); // Discard first sample
  uint16_t sleepPotRef = analogRead(POT_PIN);

#if defined(__AVR_ATtiny85__)
  // Enable Pin Change Interrupt on PB1 (optional button instant wake)
  btnWoke = false;
  GIFR = (1 << PCIF);        // Write-1-to-clear PCIF only
  GIMSK |= (1 << PCIE);
  PCMSK |= (1 << PCINT1);

  bool woke = false;
  while (!woke) {
    // Disable ADC before sleep (~230uA saved)
    ADCSRA &= ~(1 << ADEN);

    // Atomic sleep entry: configure WDT (~250ms interrupt-only) and verify !btnWoke under cli()
    wdtFired = false;
    cli();
    if (!btnWoke) {
      wdt_reset();
      MCUSR &= ~(1 << WDRF);
      WDTCR = (1 << WDCE) | (1 << WDE);
      WDTCR = (1 << WDIE) | (1 << WDP2); // ~250ms
      set_sleep_mode(SLEEP_MODE_PWR_DOWN);
      sleep_enable();
      sei();
      sleep_cpu();
      sleep_disable();
    } else {
      sei();
    }

    // Disable WDT while awake
    cli();
    MCUSR &= ~(1 << WDRF);
    WDTCR = (1 << WDCE) | (1 << WDE);
    WDTCR = 0;
    sei();

    if (btnWoke) {
      woke = true;
      break;
    }

    // Re-enable ADC, discard first conversion, check potentiometer delta
    ADCSRA |= (1 << ADEN);
    (void)analogRead(POT_PIN);
    uint16_t curPot = analogRead(POT_PIN);
    int16_t diff = (int16_t)curPot - (int16_t)sleepPotRef;
    if (diff < 0) diff = -diff;
    if (diff >= WAKE_POT_DELTA) {
      smoothedPot = curPot;
      committedPot = curPot;
      woke = true;
    }
  }

  // CRITICAL: Unconditionally restore ADC (even when woken via btnWoke break!)
  ADCSRA |= (1 << ADEN);
  (void)analogRead(POT_PIN);

  // Disable PCINT while running
  GIMSK &= ~(1 << PCIE);
  PCMSK &= ~(1 << PCINT1);
#else
  // Portable non-ATtiny85 polling standby fallback
  bool woke = false;
  while (!woke) {
    delay(250);
    if (digitalRead(BUTTON_PIN) == LOW) { woke = true; break; }
    uint16_t curPot = analogRead(POT_PIN);
    int16_t diff = (int16_t)curPot - (int16_t)sleepPotRef;
    if (diff < 0) diff = -diff;
    if (diff >= WAKE_POT_DELTA) { smoothedPot = curPot; committedPot = curPot; woke = true; }
  }
#endif

  // Absorb the wake button press so releasing it does not cycle modes
  uint32_t now = millis();
  btnLastState    = digitalRead(BUTTON_PIN);
  btnDownMs       = now;
  btnLongHandled  = (btnLastState == LOW);
  btnLockoutUntil = now + BTN_LOCKOUT_MS;

  // Start a fresh 5-minute session
  sessionStartMs = now;
  sessionArmed   = false;
  cycleElapsedMs = 0;
  lastPhaseId    = 255;
  lastFrameMs    = now;
}

// --- Optional PB1 Button Polling ---
static void pollButton(uint32_t now) {
  if ((int32_t)(now - btnLockoutUntil) < 0) return;

  bool state = digitalRead(BUTTON_PIN);
  if (state == LOW && btnLastState == HIGH) {
    btnDownMs = now;
    btnLongHandled = false;
  } else if (state == LOW && !btnLongHandled && (now - btnDownMs >= LONG_PRESS_MS)) {
    // Long press: toggle Night Warm (strict B=0) <-> Desk Teal
    deskPalette = !deskPalette;
    btnLongHandled = true;
    triggerHaptic(HAPTIC_PULSE_MS);
  } else if (state == HIGH && btnLastState == LOW) {
    btnLockoutUntil = now + BTN_LOCKOUT_MS;
    if (!btnLongHandled && (now - btnDownMs >= 25)) {
      // Short press: cycle breathing mode & reset 5-min timer
      currentMode = (currentMode + 1) % 3;
      cycleElapsedMs = 0;
      sessionStartMs = now;
      sessionArmed = false;
      lastPhaseId = 255;
      triggerHaptic(HAPTIC_PULSE_MS);
    }
  }
  btnLastState = state;
}

// --- Breathing Mode Renderers ---
// Returns true on the frame a full breath cycle completes.
static bool renderCyclicSigh(uint16_t dtMs) {
  // Pot 0..1023 -> total inhale 2500..6000ms
  uint16_t totalInMs = 2500 + (uint16_t)(((uint32_t)committedPot * 3500UL) / 1023UL);
  uint16_t topOffMs  = 550  + (uint16_t)(((uint32_t)committedPot * 300UL)  / 1023UL); // Capped 550-850ms
  uint16_t plateauMs = 220; // Steady glitch-free pause between inhale 1 & inhale 2
  uint16_t inhale1Ms = totalInMs - topOffMs - plateauMs;
  uint16_t exhaleMs  = totalInMs * 2; // True 1:2 ratio (5.0s - 12.0s)
  uint16_t restMs    = 500 + (uint16_t)(((uint32_t)committedPot * 500UL) / 1023UL); // 0.5s - 1.0s

  uint32_t t1 = inhale1Ms;
  uint32_t t2 = t1 + plateauMs;
  uint32_t t3 = t2 + topOffMs;
  uint32_t t4 = t3 + exhaleMs;
  uint32_t totalCycle = t4 + restMs;

  cycleElapsedMs += dtMs;
  bool cycleDone = false;
  if (cycleElapsedMs >= totalCycle) {
    cycleElapsedMs %= totalCycle;
    cycleDone = true;
  }

  uint8_t phaseId;
  uint8_t bloom, lum, r, g, b;

  if (cycleElapsedMs < t1) {
    phaseId = 0;
    uint8_t u = (uint8_t)((cycleElapsedMs * 255UL) / inhale1Ms);
    uint8_t e = lut17(EASE_OUT_SINE, u);
    bloom = 20 + scale8(172, e); // 8% -> 75%
    lum   = 56 + scale8(110, e); // 22% -> 65%
    if (deskPalette) {
      r = lerp8(35, 70, e); g = lerp8(165, 210, e); b = lerp8(150, 185, e);
    } else {
      r = 255; g = lerp8(95, 145, e); b = 0;
    }
  } else if (cycleElapsedMs < t2) {
    // Steady plateau (no dip/flicker)
    phaseId = 1;
    bloom = 192;
    lum   = 166;
    if (deskPalette) { r = 70; g = 210; b = 185; }
    else             { r = 255; g = 145; b = 0;  }
  } else if (cycleElapsedMs < t3) {
    // Capped 2nd top-off sniff: bright warm gold crest (B=0 in Night Warm)
    phaseId = 2;
    uint8_t u = (uint8_t)(((cycleElapsedMs - t2) * 255UL) / topOffMs);
    uint8_t e = lut17(EASE_OUT_SINE, u);
    bloom = 192 + scale8(63, e); // 75% -> 100%
    lum   = 166 + scale8(89, e); // 65% -> 100%
    if (deskPalette) {
      r = lerp8(70, 210, e); g = lerp8(210, 245, e); b = lerp8(185, 220, e);
    } else {
      r = 255; g = lerp8(145, 210, e); b = 0;
    }
  } else if (cycleElapsedMs < t4) {
    // Passive-recoil exhale contracting to bottom 6 o'clock ember anchor
    phaseId = 3;
    uint8_t u = (uint8_t)(((cycleElapsedMs - t3) * 255UL) / exhaleMs);
    uint8_t e = lut17(EASE_OUT_RECOIL, u);
    bloom = 255 - scale8(235, e); // 100% -> 8% (upper 10 LEDs fade cleanly to 0)
    lum   = 255 - scale8(199, e); // 100% -> 22% on bottom anchor
    if (deskPalette) {
      r = lerp8(210, 200, e); g = lerp8(245, 35, e); b = lerp8(220, 0, e);
    } else {
      r = lerp8(255, 200, e); g = lerp8(140, 35, e); b = 0;
    }
  } else {
    // Clear full-exhale state: bottom anchor glowing softly in deep ember
    phaseId = 4;
    bloom = 20;
    lum   = 56;
    r = 200; g = 35; b = 0;
  }

  if (phaseId != lastPhaseId) {
    if (!(sessionArmed && cycleDone) && (phaseId == 0 || phaseId == 2 || phaseId == 3)) {
      triggerHaptic(HAPTIC_PULSE_MS);
    }
    lastPhaseId = phaseId;
  }

  renderBilateral(bloom, lum, r, g, b);
  return cycleDone;
}

static bool renderCoherent(uint16_t dtMs) {
  // Coherent / Resonance Breathing: 4.5s - 6.5s per half-cycle (centered on 5.5s = ~5.45 bpm)
  uint16_t halfMs = 4500 + (uint16_t)(((uint32_t)committedPot * 2000UL) / 1023UL);
  uint32_t totalCycle = (uint32_t)halfMs * 2UL;

  cycleElapsedMs += dtMs;
  bool cycleDone = false;
  if (cycleElapsedMs >= totalCycle) {
    cycleElapsedMs %= totalCycle;
    cycleDone = true;
  }

  uint8_t phaseId, bloom, lum, r, g, b;
  if (cycleElapsedMs < halfMs) {
    phaseId = 0;
    uint8_t u = (uint8_t)((cycleElapsedMs * 255UL) / halfMs);
    uint8_t e = lut17(EASE_OUT_SINE, u);
    bloom = 20 + scale8(235, e);
    lum   = 56 + scale8(199, e);
    if (deskPalette) { r = lerp8(35, 160, e); g = lerp8(170, 235, e); b = lerp8(160, 210, e); }
    else             { r = 255; g = lerp8(95, 195, e); b = 0; }
  } else {
    phaseId = 1;
    uint8_t u = (uint8_t)(((cycleElapsedMs - halfMs) * 255UL) / halfMs);
    uint8_t e = lut17(EASE_OUT_RECOIL, u);
    bloom = 255 - scale8(235, e);
    lum   = 255 - scale8(199, e);
    if (deskPalette) { r = lerp8(160, 200, e); g = lerp8(235, 35, e); b = lerp8(210, 0, e); }
    else             { r = lerp8(255, 200, e); g = lerp8(145, 35, e); b = 0; }
  }

  if (phaseId != lastPhaseId) {
    if (!(sessionArmed && cycleDone)) triggerHaptic(HAPTIC_PULSE_MS);
    lastPhaseId = phaseId;
  }

  renderBilateral(bloom, lum, r, g, b);
  return cycleDone;
}

static bool renderBox(uint16_t dtMs) {
  // Box Breathing (1:1:1:1): 3.0s - 6.0s per phase with subtle ~1 Hz hold shimmer
  uint16_t phaseMs = 3000 + (uint16_t)(((uint32_t)committedPot * 3000UL) / 1023UL);
  uint32_t totalCycle = (uint32_t)phaseMs * 4UL;

  cycleElapsedMs += dtMs;
  bool cycleDone = false;
  if (cycleElapsedMs >= totalCycle) {
    cycleElapsedMs %= totalCycle;
    cycleDone = true;
  }

  uint8_t phaseId = (uint8_t)(cycleElapsedMs / phaseMs);
  if (phaseId > 3) phaseId = 3;
  uint16_t inPhase = (uint16_t)(cycleElapsedMs - (uint32_t)phaseId * phaseMs);
  uint8_t u = (uint8_t)(((uint32_t)inPhase * 255UL) / phaseMs);
  // Gentle ~1 Hz triangle shimmer (1024 ms period)
  uint8_t step64 = (uint8_t)((inPhase >> 4) & 0x3F);
  uint8_t shimmer = (step64 < 32) ? step64 : (63 - step64);

  uint8_t bloom, lum, r, g, b;
  if (phaseId == 0) {
    // Inhale
    uint8_t e = lut17(EASE_OUT_SINE, u);
    bloom = 20 + scale8(235, e);
    lum   = 56 + scale8(199, e);
    if (deskPalette) { r = lerp8(35, 160, e); g = lerp8(170, 235, e); b = lerp8(160, 210, e); }
    else             { r = 255; g = lerp8(95, 195, e); b = 0; }
  } else if (phaseId == 1) {
    // Hold full (subtle shimmer so ring feels alive)
    bloom = 255;
    lum   = 230 + (shimmer >> 1);
    if (deskPalette) { r = 160; g = 235; b = 210; }
    else             { r = 255; g = 195; b = 0;   }
  } else if (phaseId == 2) {
    // Exhale
    uint8_t e = lut17(EASE_OUT_RECOIL, u);
    bloom = 255 - scale8(235, e);
    lum   = 255 - scale8(199, e);
    if (deskPalette) { r = lerp8(160, 200, e); g = lerp8(235, 35, e); b = lerp8(210, 0, e); }
    else             { r = lerp8(255, 200, e); g = lerp8(145, 35, e); b = 0; }
  } else {
    // Hold empty on bottom anchor (subtle shimmer)
    bloom = 20;
    lum   = 52 + (shimmer >> 1);
    r = 200; g = 35; b = 0;
  }

  if (phaseId != lastPhaseId) {
    if (!(sessionArmed && cycleDone)) triggerHaptic(HAPTIC_PULSE_MS);
    lastPhaseId = phaseId;
  }

  renderBilateral(bloom, lum, r, g, b);
  return cycleDone;
}

static void renderPotPreview() {
  uint8_t master = deskPalette ? BRIGHTNESS_DESK : BRIGHTNESS_NIGHT;
  // Map 0..1023 -> 1..12 LEDs smoothly in warm gold
  uint16_t litQ4 = 16 + (uint16_t)(((uint32_t)committedPot * (uint32_t)((NUM_LEDS - 1) * 16)) / 1023UL);
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    int16_t diff = (int16_t)litQ4 - ((int16_t)i << 4);
    uint8_t v = (diff <= 0) ? 0 : ((diff >= 16) ? 255 : (uint8_t)(diff << 4));
    setPixelScaled(i, v, scale8(v, 165), 0, master);
  }
}

void setup() {
  // Always clear WDT at boot to prevent reset loops
  MCUSR = 0;
  wdt_disable();

  STRIP_INIT();
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(HAPTIC_PIN, OUTPUT);
  digitalWrite(HAPTIC_PIN, LOW);
#if defined(__AVR_ATtiny85__)
  pinMode(2, INPUT_PULLUP); // Prevent floating-pin leakage on unused PB2
  PRR |= (1 << PRUSI);      // Power down unused USI peripheral
#endif

  // Initialize potentiometer cleanly (no white-LED boot glitch)
  (void)analogRead(POT_PIN);
  smoothedPot  = analogRead(POT_PIN);
  committedPot = smoothedPot;

  clearRing();
  lastFrameMs    = millis();
  sessionStartMs = lastFrameMs;
}

void loop() {
  uint32_t now = millis();
  uint32_t elapsed = now - lastFrameMs;
  if (elapsed < FRAME_MS) return;
  lastFrameMs = now;
  uint16_t dtMs = (elapsed > 100UL) ? 100 : (uint16_t)elapsed;

  // 1. Update optional haptic pulse timer
  if (hapticRemMs > 0) {
    if (dtMs >= hapticRemMs) {
      stopHaptic();
    } else {
      hapticRemMs -= dtMs;
    }
  }

  // 2. Poll optional button on PB1
  pollButton(now);

  // 3. Read potentiometer BEFORE strip.show() to avoid LED rail ripple in ADC
  uint16_t rawPot = analogRead(POT_PIN);
  smoothedPot = (uint16_t)((smoothedPot * 3UL + rawPot + 2UL) >> 2); // Rounded 0.25 EMA
  int16_t diff = (int16_t)smoothedPot - (int16_t)committedPot;
  if (diff < 0) diff = -diff;
  if (diff >= POT_DEADBAND) {
    committedPot = smoothedPot;
    previewRemMs = POT_PREVIEW_MS;
    sessionStartMs = now; // Adjusting pace keeps session fresh
    sessionArmed = false;
  }

  // 4. Arm 5-minute session end (never interrupts mid-breath)
  if (!sessionArmed && (now - sessionStartMs >= SESSION_MS)) {
    sessionArmed = true;
  }

  // 5. Render current view
  bool cycleDone = false;
  if (previewRemMs > 0) {
    previewRemMs = (dtMs >= previewRemMs) ? 0 : (previewRemMs - dtMs);
    renderPotPreview();
  } else {
    if (currentMode == MODE_SIGH)          cycleDone = renderCyclicSigh(dtMs);
    else if (currentMode == MODE_COHERENT) cycleDone = renderCoherent(dtMs);
    else                                   cycleDone = renderBox(dtMs);
  }

  // 6. Graceful end-of-cycle standby after 5 minutes (suppresses next-inhale flash & haptic)
  if (sessionArmed && cycleDone) {
    stopHaptic();
    if (playCompletionFade()) {
      enterStandbySleep();
    } else {
      // User cancelled fade via button or knob: start fresh 5-min session
      uint32_t t = millis();
      sessionStartMs  = t;
      sessionArmed    = false;
      cycleElapsedMs  = 0;
      lastPhaseId     = 255;
      lastFrameMs     = t;
      btnLastState    = digitalRead(BUTTON_PIN);
      btnLongHandled  = (btnLastState == LOW);
      btnLockoutUntil = t + BTN_LOCKOUT_MS;
    }
    return;
  }

  strip.show();
}
