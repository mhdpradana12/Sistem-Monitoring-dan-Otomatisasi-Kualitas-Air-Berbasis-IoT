# Sistem Monitoring dan Otomatisasi Kualitas Air Berbasis IoT

Proyek sistem monitoring dan otomatisasi kualitas air untuk budidaya ikan lele berbasis IoT. ESP32 membaca suhu, kekeruhan, dan pH air, mengirimkannya ke aplikasi **Blynk**, lalu mengontrol pompa, heater, kipas, dan buzzer secara otomatis. Perangkat juga bisa dikontrol manual dari aplikasi.

## Fitur

- Monitoring suhu, kekeruhan, dan pH secara real-time di aplikasi Blynk (data dikirim tiap 2 detik).
- Notifikasi otomatis ke ponsel saat kualitas air di luar batas aman.
- Otomatisasi pompa air, heater, kipas, dan buzzer berdasarkan nilai sensor.
- Kontrol manual pompa, heater, dan kipas lewat tombol di aplikasi.

## Komponen

| Komponen | Fungsi |
|---|---|
| ESP32 | Mikrokontroler dan koneksi Wi-Fi |
| Sensor DS18B20 | Suhu |
| Sensor Turbidity DFRobot SKU SEN0189 | Kekeruhan |
| Sensor pH 4502C + probe E-201-C-9 (BNC) | pH |
| Modul relay 3 channel | Pompa, heater, kipas |
| Buzzer | Alarm pH |
| Resistor 1K + 2K | Voltage divider untuk sensor pH |

## Pin

| Fungsi | Pin ESP32 |
|---|---|
| DS18B20 (suhu) | GPIO 27 |
| Turbidity SEN0189 | GPIO 33 |
| Sensor pH 4502C | GPIO 32 |
| Relay IN1 (pompa air) | GPIO 5 |
| Relay IN2 (heater) | GPIO 4 |
| Relay IN3 (kipas) | GPIO 2 |
| Buzzer | GPIO 23 (sesuaikan dengan rangkaian) |

> Relay yang dipakai **aktif LOW**: `LOW` = menyala, `HIGH` = mati.

## Logika Otomatisasi

| Kondisi | Aksi |
|---|---|
| Suhu < 25 °C | Heater ON, kipas OFF, kirim notifikasi |
| Suhu > 30 °C | Kipas ON, heater OFF, kirim notifikasi |
| Suhu 25–30 °C | Heater dan kipas OFF |
| pH < 6,0 atau pH > 8,1 | Buzzer ON, kirim notifikasi |
| pH 6,0–8,1 | Buzzer OFF |
| Kekeruhan > 50 NTU | Pompa ON, kirim notifikasi |
| Kekeruhan ≤ 50 NTU | Pompa OFF |

Otomatisasi berhenti selama mode manual aktif (salah satu tombol manual di aplikasi sedang ON).

## Setup Blynk

1. Unduh aplikasi Blynk IoT di Play Store atau App Store, lalu buat akun.
2. Buat template baru untuk board ESP32 dengan datastream berikut:

   | Virtual Pin | Fungsi | Arah |
   |---|---|---|
   | V1 | Suhu | ESP32 → Blynk |
   | V2 | Kekeruhan (NTU) | ESP32 → Blynk |
   | V3 | pH (tipe String) | ESP32 → Blynk |
   | V4 | Tombol manual pompa | Blynk → ESP32 |
   | V5 | Tombol manual heater | Blynk → ESP32 |
   | V6 | Tombol manual kipas | Blynk → ESP32 |

   Tombol V4–V6 dibuat sebagai Switch dengan nilai ON = 1 dan OFF = 0.

3. Buat tiga event untuk notifikasi, dengan kode event persis seperti ini: `suhu_air`, `keasaman_air`, `keruh_air`.
4. Buat device dari template tersebut, lalu salin `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, dan `BLYNK_AUTH_TOKEN`.

## Cara Memakai

1. Pasang library berikut lewat Library Manager Arduino IDE: **Blynk**, **OneWire**, **DallasTemperature**.
2. Buka file `.ino`, lalu isi `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`, serta `ssid` dan `pass` Wi-Fi.
3. Pilih board ESP32, lalu upload.
4. Buka Serial Monitor (9600 baud) untuk melihat pembacaan sensor.

> **Jangan commit auth token dan password Wi-Fi ke GitHub.** Kosongkan lagi nilainya sebelum push.

## Kalibrasi

Nilai kalibrasi di kode hanyalah contoh. Lakukan kalibrasi ulang untuk sensor dan kondisi air kamu.

**Sensor kekeruhan**

- Buat air keruh sebagai pembanding, misalnya dengan serbuk kopi.
- Catat nilai ADC saat air bersih dan saat air keruh, lalu isi `ADC_CLEAN` dan `ADC_DIRTY` di fungsi `convertToNTU` (nilai saat ini 1600 dan 700).

**Sensor pH**

- Gunakan serbuk pH hidroponik (buffer pH 4 dan pH 7).
- Ukur tegangan sensor pada tiap larutan, lalu isi `PH4` dan `PH7` di kode (nilai saat ini 3,1 V dan 2,75 V).

## Catatan

Sensor pH memiliki output 5V, sedangkan ADC ESP32 hanya bisa membaca sampai 3,3V. Buat rangkaian **voltage divider** dengan resistor **1K** (atas) dan **2K** (bawah, ke GND) agar output sensor turun menjadi sekitar 3,3V. Kode menghitung tegangan dengan referensi 5V (`5 / 4095.0`), sehingga hasilnya kembali ke skala tegangan asli sensor.

Enjoy it!
