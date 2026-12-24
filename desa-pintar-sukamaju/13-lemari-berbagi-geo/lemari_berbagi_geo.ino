// Lemari Berbagi Pintar - Kak Geo (Desa Pintar Sukamaju)
// Sensor berat di bawah rak + sensor pintu.
// Pintu ditutup & berat bertambah -> kabar ke grup Telegram warga: "Lemari baru diisi!"
// LED hijau = ada isi, merah = kosong. Lemari kosong -> pengurus desa diingatkan.
// Data berat, status, dan buka-tutup pintu dikirim ke Node-RED lewat MQTT.
//
// Rangkaian:
//   Load cell (4 kabel) -> modul HX711: E+, E-, A+, A-
//   HX711: VCC -> 3V3, GND -> GND, DT -> GPIO16, SCK -> GPIO4
//   Sensor pintu reed switch: satu kaki -> GPIO27, kaki lain -> GND (pakai pull-up internal)
//   LED RGB katoda bersama: R -> 220 ohm -> GPIO25, G -> 220 ohm -> GPIO26, katoda -> GND
//   ESP32 diberi daya adaptor 5V lewat USB / VIN
//
// Library: HX711 (bogde), UniversalTelegramBot, ArduinoJson, PubSubClient

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <PubSubClient.h>
#include "HX711.h"

const char* WIFI_SSID = "WiFi_Desa_Sukamaju";
const char* WIFI_PASS = "password_wifi";
const char* MQTT_HOST = "192.168.1.10";      // IP server Pak Kades
const char* MQTT_USER = "geo";               // akun MQTT Kak Geo
const char* MQTT_PASS = "password_geo";
#define BOT_TOKEN       "ISI_TOKEN_BOT_TELEGRAM"
#define CHAT_WARGA      "ISI_CHAT_ID_GRUP_WARGA"     // kabar lemari diisi
#define CHAT_PENGURUS   "ISI_CHAT_ID_PENGURUS"       // pengingat lemari kosong

#define PIN_DT    16
#define PIN_SCK   4
#define PIN_PINTU 27
#define PIN_R     25
#define PIN_G     26
const float KALIBRASI = 420.0;               // ganti hasil kalibrasi timbanganmu
const float BATAS_KOSONG = 150;              // gram, di bawah ini dianggap kosong
const float MIN_TAMBAH = 200;                // gram, tambahan minimal dianggap "diisi"
const unsigned long JEDA_INGAT = 6UL * 3600000UL;   // ingatkan pengurus maks tiap 6 jam

HX711 timbang;
WiFiClient net;
PubSubClient mqtt(net);
WiFiClientSecure tls;
UniversalTelegramBot bot(BOT_TOKEN, tls);

float beratSebelum = 0;
bool pintuTerbukaLalu = false, kosong = false;
unsigned long lastIngat = 0, lastKirim = 0;

float bacaBerat() {
  float g = timbang.get_units(10);           // rata-rata 10 bacaan
  return g < 0 ? 0 : g;
}

void lampu(bool adaIsi) {
  digitalWrite(PIN_G, adaIsi ? HIGH : LOW);
  digitalWrite(PIN_R, adaIsi ? LOW : HIGH);
}

void kirimStatus(float g, bool pintu) {
  char json[96];
  snprintf(json, sizeof(json), "{\"berat\":%.0f,\"status\":\"%s\",\"pintu\":\"%s\"}",
           g, kosong ? "KOSONG" : "ADA ISI", pintu ? "BUKA" : "TUTUP");
  mqtt.publish("desa/geo/lemari", json);
}

void cekIsi(float g) {
  bool kosongSekarang = g < BATAS_KOSONG;
  if (kosongSekarang && (!kosong || millis() - lastIngat > JEDA_INGAT)) {
    bot.sendMessage(CHAT_PENGURUS, "Lemari berbagi di depan balai desa KOSONG. Yuk diisi lagi!", "");
    lastIngat = millis();
  }
  kosong = kosongSekarang;
  lampu(!kosong);
}

void sambung() {
  if (mqtt.connect("esp32-geo", MQTT_USER, MQTT_PASS)) Serial.println("MQTT tersambung");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PINTU, INPUT_PULLUP);          // tertutup = LOW (magnet dekat)
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT);
  timbang.begin(PIN_DT, PIN_SCK);
  timbang.set_scale(KALIBRASI);
  timbang.tare();                            // kosongkan rak saat pertama dinyalakan
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  tls.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  mqtt.setServer(MQTT_HOST, 1883);
  beratSebelum = bacaBerat();
  cekIsi(beratSebelum);
}

void loop() {
  if (!mqtt.connected()) sambung();
  mqtt.loop();

  bool pintuBuka = digitalRead(PIN_PINTU) == HIGH;
  if (pintuBuka && !pintuTerbukaLalu) {      // pintu baru dibuka
    mqtt.publish("desa/geo/pintu", "BUKA");
  }
  if (!pintuBuka && pintuTerbukaLalu) {      // pintu baru ditutup
    mqtt.publish("desa/geo/pintu", "TUTUP");
    delay(2000);                             // tunggu rak tenang
    float g = bacaBerat();
    float selisih = g - beratSebelum;
    if (selisih >= MIN_TAMBAH) {
      String pesan = "Lemari berbagi baru diisi! (+" + String(selisih / 1000.0, 1) + " kg). Silakan ambil yang dibutuhkan.";
      bot.sendMessage(CHAT_WARGA, pesan, "");
    }
    beratSebelum = g;
    cekIsi(g);
    kirimStatus(g, false);
  }
  pintuTerbukaLalu = pintuBuka;

  if (millis() - lastKirim > 10000) {        // laporan rutin tiap 10 detik
    lastKirim = millis();
    float g = bacaBerat();
    cekIsi(g);
    kirimStatus(g, pintuBuka);
  }
  delay(100);
}
