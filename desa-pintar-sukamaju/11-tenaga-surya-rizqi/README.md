# Permintaan Warga: Rumah Tenaga Surya (Kak Rizqi)

Panel surya mengisi aki. ESP32 memantau daya panel dan tegangan aki. Selama aki cukup, lampu dan kipas memakai listrik surya; saat aki lemah, relay otomatis memindahkan beban ke listrik PLN.

Sistem ini **off-grid** (aki + pindah sumber otomatis): tidak tersambung dan tidak menyuntik listrik ke jaringan PLN, jadi tetap menyala saat mati lampu selama aki masih cukup.

> **Catatan:** kode ini belum diuji di alat asli. Uji dulu sebelum dipakai, dan isi sendiri nama WiFi, password, serta alamat server.

## File
- `surya_rizqi.ino` (ESP32)
- `dashboard_surya.js` (function node Node-RED: watt, % aki, Rp hemat)

## Bahan
- Panel surya 100 Wp
- Solar charge controller 12V
- Aki 12V (deep cycle lebih awet)
- Inverter 12V ke 220V (sesuai daya lampu + kipas)
- ESP32
- PZEM-017 (DC) + shunt 50A
- Modul RS485 (MAX485)
- Relay changeover 2 channel, kontak minimal 10A 250VAC
- Resistor 100k dan 27k
- LM2596 (diatur 5V)

## Wiring
![Wiring Rumah Tenaga Surya Kak Rizqi](wiring.png)

- Panel > PZEM-017 (shunt) > solar charge controller > aki 12V > inverter
- Relay (L dan N): COM > beban, NO > output inverter, NC > PLN. Relay mati = beban pakai PLN
- PZEM-017 A/B > MAX485 A/B; MAX485 RO > GPIO 16, DI > GPIO 17, DE+RE > GPIO 4
- Aki(+) > 100k > GPIO 34 > 27k > GND
- Relay IN1 + IN2 > GPIO 26
- Aki 12V > LM2596 (5V) > VIN ESP32

## Logika
- Aki >= 12,8 V: beban pakai surya
- Aki <= 12,0 V: beban pindah ke PLN
- Jeda minimal 1 menit antar perpindahan supaya relay tidak bolak-balik
- Logika jalan di ESP32, tetap bekerja walau Wi-Fi mati

## Library
- PubSubClient
- ModbusMaster

## Topik MQTT
- `desa/rizqi/surya`: data panel dan aki (JSON, tiap 5 detik)
- `desa/rizqi/sumber`: SURYA / PLN

## Catatan tambahan
- Bagian 220V (inverter, relay, PLN) wajib dipasang orang yang paham kelistrikan. Pakai MCB dan sekring di jalur aki.
- Kalibrasi pembacaan tegangan aki dengan multimeter.
- % aki hanya perkiraan dari tegangan; paling akurat saat aki tidak dibebani.
- Besar penghematan tergantung ukuran panel, cuaca, dan pemakaian. Tarif di `dashboard_surya.js` sesuaikan dengan golongan rumahmu.
- Mau tersambung ke jaringan PLN (on-grid)? Itu butuh inverter grid-tie dan izin PLN. Sejak Permen ESDM No. 2 Tahun 2024, kelebihan listrik yang masuk ke PLN tidak lagi mengurangi tagihan.
