# Permintaan Warga: Pos Ronda Pintar (Kak Alvin)

Sensor gerak dan kamera di jalan masuk desa. Di jam rawan (22.00–05.00), ada gerakan langsung difoto, fotonya dikirim ke grup Telegram warga yang jaga, dan sirene di pos ronda berbunyi. Di luar jam rawan, kejadian hanya dicatat. Semua kejadian dan fotonya tampil di dashboard Node-RED.

> **Catatan:** kode ini belum diuji di alat asli. Uji dulu sebelum dipakai, dan isi sendiri nama WiFi, password, alamat server, token bot, dan chat ID Telegram.

![Wiring Pos Ronda Pintar Kak Alvin](wiring.png)

## File
- `pos_ronda_alvin.ino` (ESP32-CAM)
- `dashboard_ronda.js` (function node Node-RED: riwayat kejadian + foto)

## Bahan
- ESP32-CAM (AI-Thinker) + adaptor USB-TTL untuk upload
- Sensor gerak PIR HC-SR501
- Modul relay 1 channel
- Sirene 12V + adaptor 12V
- Catu daya 5V minimal 2A
- Kotak tahan air untuk dipasang di tiang

## Wiring
- PIR: VCC > 5V, GND > GND, OUT > GPIO 13
- Relay: IN > GPIO 14, VCC > 5V, GND > GND
- Sirene: +12V > COM relay, NO relay > sirene(+), sirene(–) > GND 12V
- Lampu kilat bawaan ESP32-CAM (GPIO 4) menyala saat memotret malam hari

## Cara kerja
- Gerakan + jam rawan: foto, kirim ke Telegram, sirene 30 detik
- Gerakan di luar jam rawan: foto dan catat saja
- Jeda 20 detik antar kejadian supaya tidak spam
- Sirene bisa dimatikan dari dashboard (`desa/alvin/sirene` = `OFF`)

## Telegram
1. Buat bot di @BotFather, salin token ke `BOT_TOKEN`
2. Masukkan bot ke grup ronda, ambil chat ID grup, isi ke `CHAT_ID`

## Topik MQTT
- `desa/alvin/kejadian`: jam dan status rawan (JSON)
- `desa/alvin/foto`: foto JPEG
- `desa/alvin/sirene`: kirim `OFF` untuk mematikan sirene
- `desa/alvin/sirene/status`: ON / OFF

## Catatan tambahan
- Alat ini membantu ronda, bukan pengganti warga yang berjaga.
- Pasang kamera menghadap jalan desa, bukan ke rumah atau halaman orang.
- PIR bisa terpicu hewan atau angin panas. Atur sensitivitas dan jeda di modul PIR.
- Jam diambil dari internet (NTP). Kalau Wi-Fi mati, jam belum sinkron dan semua gerakan dianggap jam rawan.
