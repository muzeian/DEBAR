<p align="center">
  <img src="D-001.png" alt="((DEBAR)) — Awikworks x 97Kobo Lab" width="100%">
</p>

# ((DEBAR))

**((DEBAR))** adalah lokakarya **Awikworks DIWO (Do It With Others)** perakitan instrumen osilator berbasis mikrokontroler **Wemos D1 Mini**. Partisipan akan merangkai sirkuit synthesizer *Frequency Modulation* (FM) sederhana dengan satu potensiometer yang dikendalikan secara nirkabel menggunakan smartphone sebagai *sequencer*. Program ini membekali peserta dengan perangkat tata suara eksperimental yang fungsional dan siap diintegrasikan untuk kebutuhan performa secara langsung.

Untuk merakit instrumen ini, setiap partisipan membutuhkan satu unit mikrokontroler **Wemos D1 Mini**, satu buah **Potensiometer Linear (B10K atau B50K)**, dan **Kabel Micro USB**. Sirkuit dirangkai membentuk filter audio sederhana yang terdiri dari komponen satu **Resistor 270 Ohm**, satu **Kapasitor 100nF**, serta satu **Kapasitor 10uF**. Rangkaian elektronika tersebut kemudian disalurkan ke sebuah **Socket Audio 3.5mm female** sebagai jalur keluaran akhir menuju speaker atau mixer. Seluruh rangkaian ini disolder pada sebuah **PCB**.

### Daftar Komponen

| Komponen | Spesifikasi / Catatan | Jumlah |
| --- | --- | :---: |
| Mikrokontroler | Wemos D1 Mini (ESP8266) | 1 |
| Potensiometer | Linear B10K atau B50K | 1 |
| Resistor | 270 Ohm | 1 |
| Kapasitor | 100nF (kode `104`) | 1 |
| Kapasitor Elektrolit (Elco) | 10uF | 1 |
| Socket Audio | 3.5mm female | 1 |
| PCB | Custom PCB `((DEBAR))` (30 × 50 mm) | 1 |
| Kabel Data / Daya | Kabel Micro USB | 1 |

---

## Desain PCB — Penghormatan untuk *Memanah*

<p align="center">
  <img src="Henk%20Ngantung%20-%20Memanah.jpg" alt="Henk Ngantung - Memanah (1943–1944)" width="560">
</p>

Gambar PCB `((DEBAR))` terinspirasi dari lukisan ikonik karya pelukis **Henk Ngantung** berjudul *Memanah* yang mulai dikerjakan pada tahun 1943 dan rampung pada 7 September 1944. Lukisan ini menjadi salah satu saksi sejarah penting pada masa awal kemerdekaan Indonesia.

Berkas siap cetak PCB tersedia di [`PCB/PCB-DEBAR MASTER-PRINT.pdf`](PCB/PCB-DEBAR%20MASTER-PRINT.pdf).

---

## Panduan Perakitan

<p align="center">
  <img src="Instruction.png" alt="Panduan Perakitan ((DEBAR))" width="100%">
</p>

---

## Firmware (`debar_firmware`)

Firmware berada di folder [`debar_firmware/`](debar_firmware/) dan dibangun untuk **Wemos D1 Mini (ESP8266)** dengan konfigurasi berikut:

- **Sintesis Audio**: Dua osilator FM berbasis pustaka **Mozzi** (`CARRIER_HZ = 440 Hz`, `MODULATOR_HZ = 110 Hz`) dengan keluaran audio PDM melalui pin `GPIO3 / RX`.
- **Kontrol Perangkat Keras**: Potensiometer pada pin analog `A0` mengatur batas maksimum kedalaman modulasi FM (*global FM depth*).
- **Sequencer Nirkabel**: Wemos D1 Mini berjalan sebagai Wi-Fi Access Point (`192.168.4.1`) yang menyajikan antarmuka web radial *8-step Baby-8 sequencer* melalui HTTP (port `80`) dan WebSocket (port `81`) dengan kontrol per-step, *gate*, tempo `40–800 BPM`, serta mode putar *Forward*, *Reverse*, dan *Random*.

### Persiapan Upload Firmware

1. Pasang pustaka Arduino yang diperlukan:
   - **Mozzi** (`2.0.4+`)
   - **WebSockets** oleh Markus Sattler (`2.x`)
2. Buka [`debar_firmware/debar_firmware.ino`](debar_firmware/debar_firmware.ino) di Arduino IDE dan sesuaikan `AP_SSID` serta `AP_PASS` (minimal 8 karakter).
3. Pilih board **LOLIN(WEMOS) D1 R2 & mini** dengan CPU Frequency **160 MHz**, lalu unggah ke Wemos D1 Mini.
4. Hubungkan smartphone ke jaringan Wi-Fi Access Point yang dibuat oleh perangkat, lalu buka `http://192.168.4.1` di peramban.

---

## Dokumentasi Workshop

Berikut dokumentasi kit dan kegiatan lokakarya `((DEBAR))`:

<table>
  <tr>
    <td align="center" width="50%">
      <img src="Dokumentasi/5207adae-d667-45d5-bbc5-247e6b522b3d.jpg" alt="PCB ((DEBAR))" width="100%">
      <br><sub>PCB kustom <code>((DEBAR))</code></sub>
    </td>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_0702.jpg" alt="Kit ((DEBAR)) dalam kemasan" width="100%">
      <br><sub>Kit perakitan <code>((DEBAR))</code> siap lokakarya</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_0704.jpg" alt="Kemasan kit ((DEBAR))" width="100%">
      <br><sub>Deretan kit <code>((DEBAR))</code></sub>
    </td>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_5801.JPG" alt="Sesi merakit di lokakarya ((DEBAR))" width="100%">
      <br><sub>Peserta merakit dan menyolder rangkaian</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_5811.JPG" alt="Peserta lokakarya ((DEBAR))" width="100%">
      <br><sub>Peserta menunjukkan hasil rakitan</sub>
    </td>
    <td align="center" width="50%">
      <img src="Dokumentasi/IMG_5870.JPG" alt="Foto bersama lokakarya ((DEBAR))" width="100%">
      <br><sub>Foto bersama setelah lokakarya</sub>
    </td>
  </tr>
</table>

---

## Struktur Repositori

```text
DEBAR/
├── D-001.png                          # Banner utama
├── Henk Ngantung - Memanah.jpg        # Referensi lukisan inspirasi desain PCB
├── Instruction.png                    # Panduan perakitan & penyolderan
├── README.md                          # Dokumentasi repositori
├── .gitignore                         # Daftar file yang diabaikan Git
├── Dokumentasi/                       # Foto kit dan kegiatan lokakarya
├── PCB/
│   └── PCB-DEBAR MASTER-PRINT.pdf     # Layout PCB siap cetak (30x50mm)
└── debar_firmware/
    ├── debar_firmware.ino             # Sketch utama ESP8266 / Mozzi FM synth
    ├── web_page.h                     # Antarmuka web sequencer (PROGMEM)
    ├── logo_asset.h                   # Aset SVG inline untuk UI web
    ├── logotype.svg                   # Logotype ((DEBAR))
    ├── awikworks.png                  # Logo Awikworks
    ├── monkey-dance.gif               # Aset animasi UI
    └── test_preview.html              # Pratinjau lokal antarmuka web
```
