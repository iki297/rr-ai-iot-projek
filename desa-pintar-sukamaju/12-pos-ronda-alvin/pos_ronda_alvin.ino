// Pos Ronda Pintar - Kak Alvin (Desa Pintar Sukamaju)
// Ada gerakan di jalan masuk desa -> ESP32-CAM memotret.
// Jam rawan (22.00-05.00): foto dikirim ke Telegram warga yang jaga + sirene di pos ronda bunyi.
// Di luar jam rawan: kejadian hanya dicatat, sirene diam.
// Semua kejadian + foto dikirim ke Node-RED lewat MQTT.
//
// Rangkaian (board ESP32-CAM AI-Thinker):
//   Sensor PIR HC-SR501: VCC -> 5V, GND -> GND, OUT -> GPIO13
//   Modul relay 1 channel: IN -> GPIO14, VCC -> 5V, GND -> GND
//   Sirene 12V: +12V adaptor -> COM relay, NO relay -> sirene(+), sirene(-) -> GND adaptor 12V
//   ESP32-CAM pakai catu 5V minimal 2A (pin 5V dan GND)
//   Upload kode lewat adaptor USB-TTL (GPIO0 ke GND saat upload)
//
// Library: PubSubClient (kamera & Telegram sudah ada di paket board ESP32)

#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <time.h>

const char* WIFI_SSID = "WiFi_Desa_Sukamaju";
const char* WIFI_PASS = "password_wifi";
const char* MQTT_HOST = "192.168.1.10";      // IP server Pak Kades
const char* MQTT_USER = "alvin";             // akun MQTT Kak Alvin
const char* MQTT_PASS = "password_alvin";
String BOT_TOKEN = "ISI_TOKEN_BOT_TELEGRAM"; // dari @BotFather
String CHAT_ID   = "ISI_CHAT_ID_GRUP_RONDA"; // grup Telegram warga ronda

#define PIN_PIR    13
#define PIN_SIRENE 14
#define PIN_FLASH  4
const int JAM_MULAI = 22, JAM_SELESAI = 5;   // jam rawan 22.00 - 05.00 WIB
const unsigned long LAMA_SIRENE = 30000;     // sirene bunyi 30 detik
const unsigned long JEDA_KEJADIAN = 20000;   // jeda minimal antar kejadian

WiFiClient net;
PubSubClient mqtt(net);
unsigned long sireneMulai = 0, lastKejadian = 0;
bool sireneNyala = false;

// --- kamera AI-Thinker ---
void mulaiKamera() {
  camera_config_t k;
  k.ledc_channel = LEDC_CHANNEL_0; k.ledc_timer = LEDC_TIMER_0;
  k.pin_d0 = 5; k.pin_d1 = 18; k.pin_d2 = 19; k.pin_d3 = 21;
  k.pin_d4 = 36; k.pin_d5 = 39; k.pin_d6 = 34; k.pin_d7 = 35;
  k.pin_xclk = 0; k.pin_pclk = 22; k.pin_vsync = 25; k.pin_href = 23;
  k.pin_sccb_sda = 26; k.pin_sccb_scl = 27; k.pin_pwdn = 32; k.pin_reset = -1;
  k.xclk_freq_hz = 20000000; k.pixel_format = PIXFORMAT_JPEG;
  k.frame_size = FRAMESIZE_VGA; k.jpeg_quality = 12; k.fb_count = 1;
  k.grab_mode = CAMERA_GRAB_LATEST; k.fb_location = CAMERA_FB_IN_PSRAM;
  if (esp_camera_init(&k) != ESP_OK) { Serial.println("Kamera gagal"); delay(3000); ESP.restart(); }
}

bool jamRawan() {
  struct tm t;
  if (!getLocalTime(&t)) return true;        // jam belum sinkron: anggap rawan
  return t.tm_hour >= JAM_MULAI || t.tm_hour < JAM_SELESAI;
}

String jamSekarang() {
  struct tm t; char s[20];
  if (!getLocalTime(&t)) return "--:--";
  strftime(s, sizeof(s), "%d/%m %H:%M:%S", &t);
  return String(s);
}

// kirim foto ke Telegram (multipart/form-data)
void kirimTelegram(camera_fb_t* fb, String caption) {
  WiFiClientSecure tls; tls.setInsecure();
  if (!tls.connect("api.telegram.org", 443)) return;
  String b = "RondaPintar";
  String head = "--" + b + "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + CHAT_ID +
                "\r\n--" + b + "\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\n" + caption +
                "\r\n--" + b + "\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"ronda.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + b + "--\r\n";
  tls.println("POST /bot" + BOT_TOKEN + "/sendPhoto HTTP/1.1");
  tls.println("Host: api.telegram.org");
  tls.println("Content-Length: " + String(head.length() + fb->len + tail.length()));
  tls.println("Content-Type: multipart/form-data; boundary=" + b);
  tls.println();
  tls.print(head);
  for (size_t i = 0; i < fb->len; i += 1024) tls.write(fb->buf + i, min((size_t)1024, fb->len - i));
  tls.print(tail);
  unsigned long t0 = millis();
  while (tls.connected() && millis() - t0 < 8000) { while (tls.available()) tls.read(); delay(10); }
  tls.stop();
}

void sirene(bool nyala) {
  digitalWrite(PIN_SIRENE, nyala ? HIGH : LOW);
  sireneNyala = nyala;
  if (nyala) sireneMulai = millis();
  mqtt.publish("desa/alvin/sirene/status", nyala ? "ON" : "OFF", true);
}

void terimaPesan(char* topic, byte* payload, unsigned int len) {
  String isi; for (unsigned int i = 0; i < len; i++) isi += (char)payload[i];
  if (String(topic) == "desa/alvin/sirene" && isi == "OFF") sirene(false);  // tombol di dashboard
}

void sambung() {
  while (!mqtt.connected()) {
    if (mqtt.connect("esp32cam-alvin", MQTT_USER, MQTT_PASS)) mqtt.subscribe("desa/alvin/sirene");
    else delay(3000);
  }
}

void kejadian() {
  bool rawan = jamRawan();
  if (rawan) digitalWrite(PIN_FLASH, HIGH);  // lampu kilat saat malam
  delay(150);
  camera_fb_t* fb = esp_camera_fb_get();
  digitalWrite(PIN_FLASH, LOW);
  String jam = jamSekarang();
  char info[96];
  snprintf(info, sizeof(info), "{\"jam\":\"%s\",\"rawan\":%s}", jam.c_str(), rawan ? "true" : "false");
  mqtt.publish("desa/alvin/kejadian", info);
  if (fb) {
    mqtt.publish("desa/alvin/foto", fb->buf, fb->len);   // foto untuk dashboard
    if (rawan) kirimTelegram(fb, "Ada gerakan di jalan masuk desa! " + jam);
    esp_camera_fb_return(fb);
  }
  if (rawan) sirene(true);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_SIRENE, OUTPUT); digitalWrite(PIN_SIRENE, LOW);
  pinMode(PIN_FLASH, OUTPUT);  digitalWrite(PIN_FLASH, LOW);
  mulaiKamera();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  configTime(7 * 3600, 0, "pool.ntp.org");    // WIB = UTC+7
  mqtt.setServer(MQTT_HOST, 1883);
  mqtt.setBufferSize(60000);                   // cukup untuk foto VGA
  mqtt.setCallback(terimaPesan);
  delay(30000);                                // PIR butuh waktu pemanasan
}

void loop() {
  if (!mqtt.connected()) sambung();
  mqtt.loop();
  if (digitalRead(PIN_PIR) == HIGH && millis() - lastKejadian > JEDA_KEJADIAN) {
    lastKejadian = millis();
    kejadian();
  }
  if (sireneNyala && millis() - sireneMulai > LAMA_SIRENE) sirene(false);
}
