<p align="center">
  <img src="D-001.png" alt="((DEBAR)) — Awikworks x 97Kobo Lab" width="100%">
</p>

# ((DEBAR))

**((DEBAR))** is an **Awikworks DIWO (Do It With Others)** workshop for assembling a **Wemos D1 Mini** microcontroller-based oscillator instrument. Participants build a simple Frequency Modulation (FM) synthesizer circuit with a single potentiometer, wirelessly controlled using a smartphone as a sequencer. The program equips participants with a functional experimental sound-making device ready to be integrated into live performances.

To assemble this instrument, each participant needs one **Wemos D1 Mini** microcontroller, one **Linear Potentiometer (B10K or B50K)**, and a **Micro USB cable**. The circuit forms a simple audio filter built from one **270 Ohm resistor**, one **100nF capacitor**, and one **10uF capacitor**. This electronic circuit is routed to a **3.5mm female audio socket** as the final output path to a speaker or mixer. All components are soldered onto a custom **PCB**. .

### Bill of Materials (BOM)

| Component | Specification / Notes | Qty |
| --- | --- | :---: |
| Microcontroller | Wemos D1 Mini (ESP8266) | 1 |
| Potentiometer | Linear B10K or B50K | 1 |
| Resistor | 270 Ohm | 1 |
| Capacitor | 100nF (code `104`) | 1 |
| Electrolytic Capacitor | 10uF | 1 |
| Audio Socket | 3.5mm female | 1 |
| PCB | Custom `((DEBAR))` PCB (30 × 50 mm) | 1 |
| Power / Data Cable | Micro USB cable | 1 |

---

## PCB Design — Tribute to *Memanah*

<p align="center">
  <img src="Henk%20Ngantung%20-%20Memanah.jpg" alt="Henk Ngantung - Memanah (1943–1944)" width="560">
</p>

The `((DEBAR))` PCB artwork is inspired by the iconic painting *Memanah* ("The Archer") by Indonesian painter **Henk Ngantung**, which was started in 1943 and completed on 7 September 1944. The painting stands as an important historical witness to the early period of Indonesian independence.

The print-ready PCB layout is available at [`PCB/PCB-DEBAR MASTER-PRINT.pdf`](PCB/PCB-DEBAR%20MASTER-PRINT.pdf).

---

## Assembly Instructions

<p align="center">
  <img src="Instruction.png" alt="((DEBAR)) Assembly Instructions" width="100%">
</p>

---

## Firmware (`debar_firmware`)

The firmware is located in [`debar_firmware/`](debar_firmware/) and targets the **Wemos D1 Mini (ESP8266)** with the following architecture:

- **Audio Synthesis**: Two-oscillator FM synthesis powered by the **Mozzi** library (`CARRIER_HZ = 440 Hz`, `MODULATOR_HZ = 110 Hz`), outputting PDM audio via `GPIO3 / RX`.
- **Hardware Control**: A potentiometer connected to analog pin `A0` sets the global FM-depth ceiling.
- **Wireless Sequencer**: The Wemos D1 Mini hosts a Wi-Fi Access Point (`192.168.4.1`) serving a radial 8-step Baby-8 web sequencer over HTTP (port `80`) and WebSocket (port `81`), with per-step depth and gate controls, `40–800 BPM` tempo, and Forward, Reverse, and Random playback modes.

### Flashing the Firmware

1. Install the required Arduino libraries:
   - **Mozzi** (`2.0.4+`)
   - **WebSockets** by Markus Sattler (`2.x`)
2. Open [`debar_firmware/debar_firmware.ino`](debar_firmware/debar_firmware.ino) in the Arduino IDE and configure `AP_SSID` and `AP_PASS` (at least 8 characters).
3. Select the **LOLIN(WEMOS) D1 R2 & mini** board with CPU Frequency set to **160 MHz**, then upload the sketch to the Wemos D1 Mini.
4. Connect your smartphone to the device's Wi-Fi Access Point and open `http://192.168.4.1` in your browser.

---

## Workshop Documentation

Photos from the `((DEBAR))` kits and workshop sessions:

<table>
  <tr>
    <td align="center" width="50%">
      <img src="Dokumentasi/5207adae-d667-45d5-bbc5-247e6b522b3d.jpg" alt="Custom ((DEBAR)) PCB" width="100%">
      <br><sub>Custom <code>((DEBAR))</code> PCB</sub>
    </td>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_0702.jpg" alt="Packaged ((DEBAR)) DIY kits" width="100%">
      <br><sub><code>((DEBAR))</code> DIY kits ready for the workshop</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_0704.jpg" alt="Box of ((DEBAR)) DIY kits" width="100%">
      <br><sub>Batch of packaged <code>((DEBAR))</code> kits</sub>
    </td>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_5801.JPG" alt="Participants soldering at the ((DEBAR)) workshop" width="100%">
      <br><sub>Participants assembling and soldering the circuit</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_5811.JPG" alt="Workshop participants holding their builds" width="100%">
      <br><sub>Participants with their assembled instruments</sub>
    </td>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_5870.JPG" alt="Group photo after the ((DEBAR)) workshop" width="100%">
      <br><sub>Group photo after the workshop</sub>
    </td>
  </tr>
</table>

---

## Repository Structure

```text
DEBAR/
├── D-001.png                          # Main banner
├── Henk Ngantung - Memanah.jpg        # Painting reference for the PCB artwork
├── Instruction.png                    # Assembly and soldering guide
├── README.md                          # Repository documentation
├── .gitignore                         # Git ignore rules
├── Dokumentasi/                       # Kit and workshop session photos
├── PCB/
│   └── PCB-DEBAR MASTER-PRINT.pdf     # Print-ready PCB layout (30x50mm)
└── debar_firmware/
    ├── debar_firmware.ino             # Main ESP8266 / Mozzi FM synth sketch
    ├── web_page.h                     # Web sequencer UI (PROGMEM)
    ├── logo_asset.h                   # Inline SVG logo for the web UI
    ├── logotype.svg                   # ((DEBAR)) logotype
    ├── awikworks.png                  # Awikworks logo
    ├── monkey-dance.gif               # UI animation asset
    └── test_preview.html              # Local preview of the web sequencer UI
```
