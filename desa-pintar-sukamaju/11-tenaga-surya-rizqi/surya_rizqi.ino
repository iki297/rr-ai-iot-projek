// Rumah Tenaga Surya - Kak Rizqi (Desa Pintar Sukamaju)
// Sistem OFF-GRID dengan aki + pindah sumber otomatis.
// TIDAK tersambung / tidak menyuntik listrik ke jaringan PLN.
// Lampu & kipas pakai listrik surya selama aki cukup, pindah ke PLN saat aki lemah.
//
// Rangkaian daya:
//   Panel surya 100 Wp -> solar charge controller 12V -> aki 12V
//   Aki 12V -> inverter 12V ke 220V
//   Relay changeover 2 channel (L dan N), kontak minimal 10A 250VAC:
//     COM -> beban (lampu & kipas), NO -> output inverter, NC -> listrik PLN
//     Relay mati (default/ESP32 error) = beban pakai PLN
//
// Rangkaian ESP32:
//   PZEM-017 (DC, shunt 50A) dipasang di kabel panel -> SCC, untuk tegangan, arus, watt panel
//   PZEM-017 A/B -> modul RS485 (MAX485) A/B
//   MAX485 RO -> GPIO16, DI -> GPIO17, DE+RE -> GPIO4, VCC -> 5V, GND -> GND
//   Tegangan aki: aki(+) -> 100k -> GPIO34 -> 27k -> GND   (14.6V jadi +-3.1V)
//   Relay IN1 + IN2 -> GPIO26 (keduanya bergerak bersamaan)
//   Aki 12V -> LM2596 (diatur 5V) -> ESP32 VIN
//
// Library: PubSubClient, ModbusMaster
// PERINGATAN: bagian 220V wajib dipasang orang yang paham kelistrikan.

#include <WiFi.h>
#include <PubSubClient.h>
#include <ModbusMaster.h>

const char* WIFI_SSID = "WiFi_Desa_Sukamaju";
const char* WIFI_PASS = "password_wifi";
const char* MQTT_HOST = "192.168.1.10";      // IP server Pak Kades
const char* MQTT_USER = "rizqi";             // akun MQTT Kak Rizqi
const char* MQTT_PASS = "password_rizqi";

#define RS485_RX 16
#define RS485_TX 17
#define RS485_DE 4
#define PIN_AKI 34
#define PIN_RELAY 26
#define RELAY_AKTIF HIGH                     // ganti LOW kalau modul relay aktif-low

const float PEMBAGI = (100.0 + 27.0) / 27.0; // resistor 100k dan 27k
const float BATAS_SURYA = 12.8;              // aki >= 12.8V -> pakai surya
const float BATAS_PLN   = 12.0;              // aki <= 12.0V -> pindah ke PLN
const unsigned long JEDA_PINDAH = 60000;     // minimal 1 menit antar perpindahan

WiFiClient net;
PubSubClient mqtt(net);
ModbusMaster pzem;
bool pakaiSurya = false;
unsigned long lastPindah = 0, lastKirim = 0;

void preTx()  { digitalWrite(RS485_DE, HIGH); }
void postTx() { digitalWrite(RS485_DE, LOW); }

float bacaAki() {
  long total = 0;
  for (int i = 0; i < 20; i++) { total += analogReadMilliVolts(PIN_AKI); delay(2); }
  return (total / 20.0) / 1000.0 * PEMBAGI;  // kalibrasi dengan multimeter
}

void setSumber(bool surya) {
  if (surya == pakaiSurya) return;
  if (millis() - lastPindah < JEDA_PINDAH && lastPindah != 0) return;
  digitalWrite(PIN_RELAY, surya ? RELAY_AKTIF : !RELAY_AKTIF);
  pakaiSurya = surya;
  lastPindah = millis();
  if (mqtt.connected()) mqtt.publish("desa/rizqi/sumber", surya ? "SURYA" : "PLN", true);
}

void sambung() {
  if (mqtt.connect("esp32-rizqi", MQTT_USER, MQTT_PASS)) {
    mqtt.publish("desa/rizqi/sumber", pakaiSurya ? "SURYA" : "PLN", true);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, !RELAY_AKTIF);     // mulai dari PLN
  pinMode(RS485_DE, OUTPUT);
  postTx();
  Serial2.begin(9600, SERIAL_8N2, RS485_RX, RS485_TX);  // PZEM-017: 9600 8N2
  pzem.begin(0x01, Serial2);
  pzem.preTransmission(preTx);
  pzem.postTransmission(postTx);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, 1883);
}

void loop() {
  // Logika pindah sumber jalan di ESP32, tetap bekerja walau Wi-Fi mati.
  float aki = bacaAki();
  if (aki >= BATAS_SURYA) setSumber(true);
  if (aki <= BATAS_PLN)   setSumber(false);

  if (WiFi.status() == WL_CONNECTED) {
    if (!mqtt.connected()) sambung();
    mqtt.loop();
  }

  if (millis() - lastKirim > 5000) {         // kirim tiap 5 detik
    lastKirim = millis();
    float v = 0, a = 0, w = 0, wh = 0;
    if (pzem.readInputRegisters(0x0000, 6) == pzem.ku8MBSuccess) {
      v  = pzem.getResponseBuffer(0) / 100.0;                              // V
      a  = pzem.getResponseBuffer(1) / 100.0;                              // A
      w  = ((uint32_t)pzem.getResponseBuffer(3) << 16 | pzem.getResponseBuffer(2)) / 10.0;  // W
      wh =  (uint32_t)pzem.getResponseBuffer(5) << 16 | pzem.getResponseBuffer(4);          // Wh
    }
    char json[128];
    snprintf(json, sizeof(json),
      "{\"panel_v\":%.2f,\"panel_a\":%.2f,\"panel_w\":%.1f,\"panel_wh\":%.0f,\"aki_v\":%.2f,\"sumber\":\"%s\"}",
      v, a, w, wh, aki, pakaiSurya ? "SURYA" : "PLN");
    if (mqtt.connected()) mqtt.publish("desa/rizqi/surya", json);
    Serial.println(json);
  }
  delay(200);
}
