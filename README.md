
# DESIOT_MOBIL_AI (ESP32 + Edge Impulse + Ultrasonik + Bluetooth)

Project ini adalah firmware ESP32 (Arduino framework via PlatformIO) untuk robot mobil yang memiliki 2 mode:

- **Manual**: motor dikendalikan dari Bluetooth (perintah 1 karakter).
- **Autonomous (AI)**: ESP32 membaca 5 sensor ultrasonik, menjalankan inferensi Edge Impulse, lalu mengeksekusi aksi motor berdasarkan label prediksi.

Nama perangkat Bluetooth (Classic SPP): **WILD_GET_EI_ROBOT**

---

## Fitur

- Kontrol motor 2 sisi via driver **L298N** (arah saja; tanpa PWM speed control).
- 5x sensor ultrasonik (mis. HC-SR04) sebagai input model.
- Inferensi Edge Impulse dari library lokal: `lib/DESIOT_100m_inferencing/`.
- Monitoring:
	- Serial Monitor 115200 (log aksi yang dijalankan)
	- Bluetooth: kirim string label prediksi saat mode Autonomous.

---

## Struktur penting

- `src/main.cpp` — firmware utama (Bluetooth, sensor, motor, inferensi).
- `lib/DESIOT_100m_inferencing/` — library Edge Impulse yang di-include dengan `#include <DESIOT_100m_inferencing.h>`.
- `platformio.ini` — environment PlatformIO (board esp32doit-devkit-v1, monitor 115200).

---

## Kebutuhan

### Software

- VS Code + PlatformIO extension
- Atau CLI PlatformIO (`pio`)

### Hardware

- ESP32 DOIT DevKit V1 (sesuai `platformio.ini`)
- Driver motor L298N
- 2 motor DC (kiri & kanan)
- 5 sensor ultrasonik (HC-SR04 atau setara)
- Catu daya motor terpisah (disarankan), dan **common ground** dengan ESP32

---

## Pinout

### Motor (L298N)

Kode hanya mengatur arah motor melalui pin IN1–IN4.

| Fungsi | GPIO ESP32 | Catatan |
|---|---:|---|
| IN1 (Motor Kiri 1) | 12 | `pwmmotor1_1` |
| IN2 (Motor Kiri 2) | 14 | `pwmmotor1_2` |
| IN3 (Motor Kanan 1) | 26 | `pwmmotor2_1` |
| IN4 (Motor Kanan 2) | 27 | `pwmmotor2_2` |

Catatan:

- Jika memakai pin ENA/ENB di L298N, saat ini tidak di-PWM dari firmware. Umumnya bisa:
	- pasang jumper ENA/ENB (speed selalu full), atau
	- hubungkan ENA/ENB ke 5V/3.3V sesuai modul.

### Ultrasonik (5 sensor)

| Sensor | TRIG GPIO | ECHO GPIO |
|---|---:|---:|
| S1 | 19 | 23 |
| S2 | 4 | 18 |
| S3 | 15 | 5 |
| S4 | 25 | 13 |
| S5 | 32 | 33 |

Peringatan tegangan (penting):

- Banyak modul HC-SR04 mengeluarkan **ECHO 5V**.
- GPIO ESP32 hanya aman di **3.3V**.
- Gunakan **level shifter** atau pembagi resistor (mis. 1k/2k) pada jalur ECHO, atau gunakan sensor ultrasonik yang memang 3.3V.

---

## Perintah Bluetooth (1 karakter)

Hubungkan HP/PC ke Bluetooth device **WILD_GET_EI_ROBOT**, lalu kirim karakter ASCII berikut.

### Mode switch

| Perintah | Mode |
|---:|---|
| `8` | Manual |
| `9` | Autonomous (AI) |

Saat mode berganti, motor otomatis **Idle/Stop**.

### Kontrol motor (hanya Mode Manual)

| Perintah | Aksi |
|---:|---|
| `1` | Maju (Forward) |
| `2` | Mundur (Backward) |
| `3` | Belok kanan (TurnRight) |
| `4` | Belok kiri (TurnLeft) |

Perilaku toggle:

- Jika tombol yang sama dikirim lagi, robot akan **Stop (Idle)**.
- Jika karakter selain `1`–`4` dikirim di mode Manual, robot akan **Idle**.

Di mode Autonomous, perintah `1`–`4` diabaikan.

---

## Cara kerja Autonomous (AI)

Di `src/main.cpp`:

- `FEATURES_COUNT = 5` → input model adalah 5 jarak ultrasonik (cm).
- `MAX_RANGE = 100.0` → jarak di-clamp maksimum 100 cm.
- Inferensi memakai `run_classifier(...)` dari Edge Impulse.
- Threshold keyakinan: `CONFIDENCE_THRESHOLD = 0.7`.

Label aksi yang dipakai firmware:

- `Straight`
- `TurnLeft`
- `TurnRight`
- `TurnRight2`

Catatan logika tambahan:

- Jika model memprediksi `Straight` tetapi sensor depan (`features[2]`, S3) < 10 cm, firmware akan memilih **TurnRight** (menghindari tabrakan).

Output monitoring:

- Serial Monitor: print `-> Aksi Dijalankan: <label>`
- Bluetooth: mengirim `<label>` (satu baris) saat mode Autonomous dan ada client.

---

## Build, Upload, dan Monitor (PlatformIO)

Konfigurasi environment ada di `platformio.ini` (env: `esp32doit-devkit-v1`).

### Via PlatformIO CLI

- Build: `pio run`
- Upload: `pio run -t upload`
- Monitor serial: `pio device monitor -b 115200`

Jika upload gagal, pastikan port benar (lihat `pio device list`).

### Via VS Code + PlatformIO

- Klik **Build** (check)
- Klik **Upload** (arrow)
- Klik **Monitor** untuk serial output

---

## Konfigurasi cepat
.DS_Store
Beberapa parameter yang sering diubah ada di `src/main.cpp`:

- `BLUETOOTH_DEVICE_NAME` — nama device Bluetooth.
- `MAX_RANGE` — batas maksimum jarak (cm).
- `CONFIDENCE_THRESHOLD` — minimal confidence agar label dipakai.
- Mapping pin motor & ultrasonik.

---

## Troubleshooting

- **Bluetooth tidak muncul**: pastikan ESP32 sudah boot normal, dan Anda memakai Bluetooth Classic (SPP), bukan BLE.
- **Motor bergetar / salah arah**: tukar kabel motor pada output L298N atau ubah mapping pin IN1–IN4.
- **Jarak ultrasonik kacau**:
	- pastikan ECHO tidak 5V langsung ke ESP32 (gunakan level shifting),
	- pastikan semua sensor punya ground yang sama,
	- periksa timeout `pulseIn(..., 30000)` (sekitar 30 ms).
- **Autonomous tidak bergerak**: cek confidence (threshold 0.7) dan pastikan urutan label model sama dengan `ACTION_LABELS`.

