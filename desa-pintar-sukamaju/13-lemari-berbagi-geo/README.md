# Permintaan Warga: Lemari Berbagi Pintar (Kak Geo)

Lemari berbagi di depan balai desa. Sensor berat di bawah rak dan sensor di pintu. Begitu ada yang menaruh makanan, warga dapat kabar di Telegram. Lampu hijau berarti ada isi, merah berarti kosong. Kalau kosong, pengurus desa diingatkan.

> **Catatan:** kode ini belum diuji di alat asli. Uji dulu sebelum dipakai, dan isi sendiri nama WiFi, password, alamat server, token bot, dan chat ID Telegram.

![Wiring Lemari Berbagi Kak Geo](wiring.png)

## File
- `lemari_berbagi_geo.ino` (ESP32)
- `dashboard_lemari.js` (function node Node-RED: berat, status, riwayat pintu)

## Bahan
- ESP32
- Load cell (misalnya 20 kg) + modul HX711
- Sensor pintu reed switch (magnet)
- LED RGB katoda bersama + 2 resistor 220 ohm
- Adaptor 5V
- Lemari kayu dengan papan rak di atas load cell

## Wiring
- Load cell > HX711 (E+, E-, A+, A-)
- HX711: VCC > 3V3, GND > GND, DT > GPIO 16, SCK > GPIO 4
- Reed switch: GPIO 27 dan GND (pull-up internal)
- LED RGB: R > 220 ohm > GPIO 25, G > 220 ohm > GPIO 26, katoda > GND

## Cara kerja
- Pintu ditutup, berat bertambah minimal 200 g: kabar "Lemari baru diisi!" ke grup warga
- Berat di bawah 150 g: lampu merah, pengurus diingatkan (maksimal tiap 6 jam)
- Laporan berat dan status ke Node-RED tiap 10 detik

## Kalibrasi timbangan
1. Kosongkan rak, nyalakan ESP32 (otomatis tare)
2. Taruh benda yang beratnya sudah diketahui, misalnya 1 kg
3. Sesuaikan `KALIBRASI` sampai angka di Serial Monitor sesuai

## Library
- HX711 (bogde)
- UniversalTelegramBot + ArduinoJson
- PubSubClient

## Topik MQTT
- `desa/geo/lemari`: berat, status, pintu (JSON)
- `desa/geo/pintu`: BUKA / TUTUP

## Catatan tambahan
- Cek makanan masih layak sebelum ditaruh dan diambil. Sensor hanya menimbang, tidak bisa menilai makanan.
- Timbangan bisa bergeser karena suhu. Tare ulang sesekali saat rak kosong.
