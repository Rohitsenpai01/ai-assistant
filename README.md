# LILITH — ESP32 AI Voice Assistant

A modular PlatformIO/Arduino firmware for an ESP32-WROOM-32 that listens via
an INMP441 I2S microphone, sends the captured audio to Google's Gemini API,
displays the reply on an SSD1306 OLED, and shows status on an RGB LED. Voice
*output* (text-to-speech) is left as a clearly-marked integration point —
see [Text-to-Speech](#text-to-speech) below.

---

## 1. Hardware Verification — Pin Map

Extracted directly from the supplied wiring diagram (`src/hardware/Pins.h`
is the single source of truth):

| Peripheral | Signal | ESP32 GPIO |
|---|---|---|
| OLED (SSD1306, I2C) | SDA | GPIO4 |
| OLED | SCL | GPIO16 |
| OLED | VDD | 3V3 |
| OLED | GND | GND |
| INMP441 (I2S mic) | BCLK/SCK | GPIO32 |
| INMP441 | WS/LRCLK | GPIO33 |
| INMP441 | SD/DATA | **GPIO21** |
| INMP441 | L/R | GND |
| INMP441 | VDD | 3V3 |
| INMP441 | GND | GND |
| MAX98357A (I2S amp) | LRC | GPIO25 |
| MAX98357A | BCLK | GPIO26 |
| MAX98357A | DIN | GPIO27 |
| RGB LED | Channel 1 | GPIO17 |
| RGB LED | Channel 2 | **GPIO21** |
| RGB LED | Channel 3 | GPIO22 |

None of these values were changed from the diagram, and none were replaced
with "standard" ESP32 I2S tutorial pins.

---

## 2. Hardware Conflicts — GPIO21

**GPIO21 is wired to two different peripherals in the diagram: the INMP441's
I2S DATA line, and one channel of the RGB LED.** These cannot both be driven
correctly at the same time — I2S claims the pin as a continuously-clocked
digital input, while the LED channel needs it as a PWM/digital output.
Whichever peripheral is configured last wins, corrupting the other.

**This firmware does not silently move either connection to a new GPIO.**
Instead, at boot (`RGBLedManager::begin()`):

- If `ENABLE_VOICE_INPUT` is `true` (the default — voice is Lilith's core
  function), GPIO21 is left **exclusively** to the INMP441. The RGB LED
  initializes only channels 1 and 3 (GPIO17, GPIO22) and prints a clear
  warning to Serial explaining why. Status colors that require channel 2
  (blue/cyan/magenta/purple) will not render as expected in this mode —
  see the comments in `RGBLedManager.cpp`.
- If you set `ENABLE_VOICE_INPUT` to `false` in `Config.h`, all three RGB
  channels initialize normally, since GPIO21 is then free.

**To get full simultaneous mic + RGB LED operation, the physical wiring
needs to change** — move the RGB LED's third channel to a free GPIO (e.g.
GPIO2, GPIO15, or GPIO19) and update `RGB_PIN_2` in `Pins.h` yourself once
you've made that call. The firmware will not make that decision for you.

---

## 3. Architecture

```
                LILITH
                  │
   ┌──────────────┴──────────────┐
   │                              │
 INPUT                          OUTPUT
   │                              │
 INMP441                     MAX98357A
 I2S mic (I2S_NUM_0)         I2S amp (I2S_NUM_1)
   │                              │
   ▼                              ▼
       ESP32-WROOM-32 ────────► Speaker
   │
   ├── OLED (SSD1306, I2C)
   ├── Wi-Fi
   ├── RGB LED (status)
   └── Gemini API (HTTPS)
```

Signal flow:

```
User speaks → INMP441 → ESP32 I2S RX → 16-bit PCM buffer → WAV (base64)
   → Gemini generateContent (audio+text prompt) → text reply
   → OLED display (+ RGB "speaking" state)
   → [optional TTS integration point] → MAX98357A → Speaker
```

Microphone input (I2S_NUM_0) and speaker output (I2S_NUM_1) run on separate
I2S peripherals and are never mixed in software.

---

## 4. Project Tree

```
Lilith/
├── platformio.ini
├── README.md
├── .gitignore
├── src/
│   ├── main.cpp
│   ├── config/
│   │   ├── Config.h
│   │   └── Secrets.h
│   ├── hardware/
│   │   ├── Pins.h
│   │   ├── DisplayManager.h / .cpp
│   │   ├── MicrophoneManager.h / .cpp
│   │   ├── SpeakerManager.h / .cpp
│   │   ├── RGBLedManager.h / .cpp
│   ├── network/
│   │   ├── WiFiManager.h / .cpp
│   ├── audio/
│   │   ├── AudioManager.h / .cpp
│   ├── ai/
│   │   ├── GeminiClient.h / .cpp
│   └── assistant/
│       ├── LilithAssistant.h / .cpp
├── test/
└── lib/
```

---

## 5. Libraries

Declared in `platformio.ini` (`lib_deps`); PlatformIO fetches them automatically:

- `adafruit/Adafruit SSD1306` — OLED driver
- `adafruit/Adafruit GFX Library` — required by SSD1306 driver
- `adafruit/Adafruit BusIO` — required by SSD1306 driver
- `bblanchon/ArduinoJson` (v7) — building/parsing Gemini's JSON

Built into the ESP32 Arduino core (no extra `lib_deps` needed):
`WiFi.h`, `WiFiClientSecure.h`, `HTTPClient.h`, `driver/i2s.h`, `Wire.h`.

---

## 6. Complete Source Code

All files are provided in full in this project — see the tree above. There
are no `// TODO` or `// implement this yourself` placeholders in any core
module. The one deliberate, explicitly-documented exception is the
text-to-speech step described below, which is an unimplemented integration
point rather than faked behavior.

---

## 7. Installation

1. Install [VS Code](https://code.visualstudio.com/) and the
   [PlatformIO IDE extension](https://platformio.org/install/ide?install=vscode).
2. Open the `Lilith/` folder in VS Code — PlatformIO will detect
   `platformio.ini` automatically.
3. Copy your Wi-Fi credentials and Gemini API key into
   `src/config/Secrets.h` (see [Gemini Configuration](#gemini-configuration)).
4. Connect the ESP32-WROOM-32 over USB.
5. Click the PlatformIO **Build** (checkmark) icon, then **Upload** (arrow
   icon), or from a terminal in the project folder:
   ```
   pio run --target upload
   ```
6. Open the Serial Monitor at 115200 baud:
   ```
   pio device monitor
   ```

---

## 8. Gemini Configuration

Open `src/config/Secrets.h` and paste your existing Gemini API key here:

```cpp
#define GEMINI_API_KEY     "YOUR_GEMINI_API_KEY"
```

That's the *only* place the key needs to go. `GeminiClient.cpp` reads it
from this macro and sends it as the `x-goog-api-key` HTTPS header on every
request; it is never printed to Serial, never written into any other
source file, and `Secrets.h` is listed in `.gitignore` so it can't be
committed by accident.

The model used is configurable in `src/config/Config.h`:

```cpp
#define GEMINI_MODEL   "gemini-2.5-flash"
```

`gemini-2.5-flash` is a stable, generally-available Gemini model on the
public `generateContent` REST endpoint
(`https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent`)
that accepts both text and inline audio (`inline_data`, base64 WAV) in the
same request — which is what `GeminiClient::sendAudio()` uses, so no
separate speech-to-text service is required for understanding what the
user said. Google's Gemini lineup moves quickly; if a newer model is
current when you build this, just update `GEMINI_MODEL`.

---

## 9. Hardware Testing (staged bring-up)

Test each subsystem independently before combining everything, in this
order:

**Test 1 — OLED.** Confirm `_display.begin()` in `LilithAssistant::begin()`
succeeds (Serial prints no OLED error) and the startup screen appears.
Checks GPIO4 (SDA) and GPIO16 (SCL).

**Test 2 — INMP441.** Set a breakpoint/log after `AudioManager::begin()`;
confirm `"Microphone (INMP441) I2S RX ready"` prints. Checks GPIO32, GPIO33,
GPIO21.

**Test 3 — MAX98357A.** Call `_audio.playTestTone()` (a 440Hz tone) from a
temporary test hook in `main.cpp` to confirm the amp/speaker chain works.
Checks GPIO25, GPIO26, GPIO27.

**Test 4 — RGB LED.** Watch the LED react as `LilithAssistant` cycles
through states. Remember: with `ENABLE_VOICE_INPUT=true`, only GPIO17 and
GPIO22 are actually driven — this is the documented GPIO21 conflict, not a
bug.

**Test 5 — Wi-Fi.** Confirm the Serial log shows `WiFi connected` and an IP
address, and the OLED's "WiFi connected" screen shows the same IP.

**Test 6 — Gemini (text).** Before adding microphone complexity, you can
sanity-check the API path by calling `_gemini.sendText("Hello")` from a
temporary hook and confirming a reply prints in Serial.

**Test 7 — Voice input.** Press the BOOT button (GPIO0) to trigger
`startListening()`, speak, and confirm `AudioManager::captureUtterance()`
followed by a Gemini response appears in Serial and on the OLED.

**Test 8 — Complete Lilith.** With everything above working, normal
operation is: press BOOT → speak → Gemini thinks → OLED shows the answer
→ RGB LED reflects each state → (optional TTS) → speaker.

---

## 10. Troubleshooting

**OLED blank**
- Check GPIO4 (SDA) and GPIO16 (SCL) wiring, 3V3, GND.
- Confirm the I2C address — try `0x3D` in `Config.h` if `0x3C` shows no
  display found.

**INMP441 silent / no audio captured**
- Check GPIO32 (BCLK), GPIO33 (WS), GPIO21 (DATA), VDD, GND.
- Confirm L/R is tied to GND (selects left channel, which this firmware
  reads via `I2S_CHANNEL_FMT_ONLY_LEFT`).

**Microphone produces zero data**
- Usually an I2S config mismatch (wrong `bits_per_sample`, wrong
  `channel_format`) or the L/R pin floating instead of grounded — the
  INMP441 stays silent if L/R isn't pulled to a defined level. Also check
  that GPIO21 isn't being fought over by the RGB LED (see the conflict
  section above).

**MAX98357A silent**
- Check GPIO25 (LRC), GPIO26 (BCLK), GPIO27 (DIN), amp power, GND, and the
  speaker connection itself.
- Confirm `ENABLE_SPEAKER` is `true` in `Config.h`.

**Gemini HTTP 401 / 403**
- Your `GEMINI_API_KEY` in `Secrets.h` is missing, invalid, or the key's
  associated project doesn't have the Gemini API enabled.

**Gemini HTTP 429**
- You've hit a rate limit or quota. Wait and retry, or check your quota in
  Google AI Studio / Google Cloud Console.

**Wi-Fi failure**
- Double-check `WIFI_SSID` / `WIFI_PASSWORD` in `Secrets.h`, and that
  `WIFI_CONNECT_TIMEOUT_MS` (`Config.h`) gives your network enough time —
  the connect attempt is bounded and will report failure rather than hang
  forever.

**ESP32 resets / reboots unexpectedly**
- Check free heap (`Serial.println(ESP.getFreeHeap())`) — audio buffers
  are the biggest RAM consumer; lower `AUDIO_MAX_RECORD_SECONDS` if you're
  tight on memory.
- Confirm the power supply can handle the MAX98357A's peak current draw
  during playback; brownouts under load are a common cause of resets.
- Avoid adding blocking `delay()` calls inside `LilithAssistant::update()`.

**RGB LED not behaving as expected**
- See [Hardware Conflicts — GPIO21](#hardware-conflicts--gpio21). In the
  default configuration this is expected, documented behavior, not a bug.

---

## 11. API & Cost

| Service | Purpose | Free tier? | Notes |
|---|---|---|---|
| Google Gemini API (`generateContent`) | Understands the user's spoken/typed request and generates Lilith's reply | Google AI Studio offers a free tier with rate limits | Free-tier limits, pricing, and model availability change over time — check the current terms at [ai.google.dev/pricing](https://ai.google.dev/pricing) before relying on this for anything beyond prototyping. Do not assume it is permanently free. |
| (Optional, not included) Text-to-speech service | Would convert Gemini's text reply into speech for the speaker | Varies by provider | See [Text-to-Speech](#text-to-speech) below. |

API key location: `src/config/Secrets.h` → `GEMINI_API_KEY`.

---

## 12. Text-to-Speech

The MAX98357A is **only an amplifier** — it plays whatever PCM samples it's
given and does not synthesize speech on its own. This firmware displays
Gemini's text reply on the OLED and shows the `SPEAKING` RGB state, but
does **not** fake voice output: `LilithAssistant::speakResponse()` contains
a clearly-commented integration point rather than a stub that pretends to
produce audio.

To add real spoken output:

1. Pick a TTS service — e.g. a Gemini TTS-capable model
   (see Google's current model list, some Gemini models support native
   audio/TTS generation) or Google Cloud Text-to-Speech. Confirm current
   pricing/free-tier status before choosing, the same way you should for
   the Gemini model itself.
2. Add a small client (mirroring `GeminiClient`'s HTTPS pattern) that sends
   the reply text and gets back raw or decodable PCM audio.
3. Feed the resulting samples to `AudioManager::playPCM()`, which already
   drives the MAX98357A over I2S_NUM_1.

`ENABLE_SPEAKER` in `Config.h` lets you disable the amplifier entirely
while you build and test the rest of the assistant.

---

## 13. Memory Management Notes

- The audio capture buffer (`AudioManager`) is allocated **once** at
  `begin()` (`AUDIO_SAMPLE_RATE * AUDIO_MAX_RECORD_SECONDS * 2` bytes) and
  reused for every utterance — no per-request heap churn.
- `GeminiClient::buildWavBase64()` does allocate a temporary buffer sized
  to the captured audio; keep `AUDIO_MAX_RECORD_SECONDS` conservative
  (default 8s ≈ 256KB raw / ~342KB base64) to leave headroom on a ~320KB
  RAM part. Lower it if you see allocation failures in Serial.
- `ArduinoJson`'s `JsonDocument` (v7) grows dynamically rather than using a
  fixed, hand-sized capacity, so it will not silently truncate — but very
  long Gemini replies still cost real heap; the system prompt asks Gemini
  to keep answers OLED-appropriate and short.
- All HTTPS/WiFi objects are stack-scoped per-request (`GeminiClient::performRequest`)
  so their buffers are released as soon as a request completes.

---

## Security

`Secrets.h` is the only place credentials live, is listed in `.gitignore`,
and is never printed to Serial, written into other source files, or
referenced in this README beyond the variable name.
