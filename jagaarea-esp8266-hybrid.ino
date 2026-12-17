#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WebSocketsServer.h>
#include <SPI.h>
#include <MFRC522.h>

// ================= KONFIGURASI WIFI & HOTSPOT =================
// 1. Koneksi ke Hotspot HP / WiFi Kos (DHCP Otomatis)
const char* WIFI_SSID = "NAMA_WIFI_ANDA";
const char* WIFI_PASS = "PASSWORD_WIFI_ANDA";

// 2. Access Point Cadangan Mandiri (IP Tetap: 192.168.4.1)
const char* AP_SSID   = "JagaArea-AP";
const char* AP_PASS   = "GANTI_PASSWORD_AP";

// ================= PIN HARDWARE (SINGLE ZONE + RFID) =================
const int PIN_LDR     = 5;  // GPIO5 (D1) — LDR Beam Sensor (Pintu Utama)
const int FLASH_BTN   = 0;  // GPIO0 (D3) — Tombol fisik FLASH (tes manual)
const int RST_PIN     = 4;  // GPIO4 (D2) — Reset RFID RC522
const int SS_PIN      = 2;  // GPIO2 (D4) — SDA/SS RFID RC522

// Kalibrasi LDR: HIGH = aman, LOW = berkas terputus
const bool LDR_ACTIVE_LOW = true;
const unsigned long ENTRY_DELAY_MS = 20000; // Jeda 20 detik akses penghuni

// UID Kartu & Gantungan Bulat RFID Terdaftar (Cek via Serial Monitor)
String validUIDs[] = {"UID_KARTU_1", "UID_KARTU_2"};
const int totalUIDs = 2;
// =====================================================================

MFRC522 mfrc522(SS_PIN, RST_PIN);
WebSocketsServer webSocket = WebSocketsServer(81);

unsigned long eventCounter = 0;
bool prevSensor = false;
unsigned long lastTriggerTime = 0;
unsigned long bypassUntil = 0;

bool isLampEventDetected(int pin) {
  int val = digitalRead(pin);
  return LDR_ACTIVE_LOW ? (val == LOW) : (val == HIGH);
}

bool isAuthorizedCard(String uid) {
  for (int i = 0; i < totalUIDs; i++) {
    if (uid.equalsIgnoreCase(validUIDs[i])) return true;
  }
  return false;
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_CONNECTED) {
    Serial.printf("[WS] Client #%u terhubung\n", num);
    long rem = (bypassUntil > millis()) ? (bypassUntil - millis()) / 1000 : 0;
    String statusMsg = "STATUS|" + String(rem);
    webSocket.sendTXT(num, statusMsg);
  } else if (type == WStype_DISCONNECTED) {
    Serial.printf("[WS] Client #%u terputus\n", num);
  } else if (type == WStype_TEXT) {
    String cmd = String((char*)payload);
    if (cmd == "RESET") {
      bypassUntil = 0;
      webSocket.broadcastTXT("RESET_OK");
      Serial.println("[WS] Sistem di-reset dari dashboard");
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(PIN_LDR, INPUT);
  pinMode(FLASH_BTN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  SPI.begin();
  mfrc522.PCD_Init();

  // Aktifkan Mode Hybrid: Station (DHCP ke Hotspot HP) + Access Point Cadangan
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  // Jalankan AP Cadangan (192.168.4.1)
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println("\n[AP Cadangan] SSID: " + String(AP_SSID) + " | IP: " + WiFi.softAPIP().toString());

  // Hubungkan ke Hotspot HP / WiFi utama
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("[WiFi STA] Menghubungkan ke " + String(WIFI_SSID));
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 30) {
    delay(300);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi STA] Terhubung! IP Lokal: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[WiFi STA] Belum konek ke hotspot utama (tetap bisa pakai JagaArea-AP 192.168.4.1)");
  }

  // Aktifkan mDNS agar bisa diakses lewat ws://jagaarea.local:81
  if (MDNS.begin("jagaarea")) {
    MDNS.addService("ws", "tcp", 81);
    Serial.println("[mDNS] Aktif! Alamat WebSocket permanen: ws://jagaarea.local:81");
  }

  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
  Serial.println("[WS Server] Siap di port 81 (0-delay)");
}

void loop() {
  MDNS.update();
  webSocket.loop();
  unsigned long now = millis();

  // 1. Cek Pembacaan Kartu / Gantungan RFID RC522
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    String uidStr = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      if (mfrc522.uid.uidByte[i] < 0x10) uidStr += "0";
      uidStr += String(mfrc522.uid.uidByte[i], HEX);
    }
    uidStr.toUpperCase();
    Serial.println("[RFID] Terbaca UID: " + uidStr);

    if (isAuthorizedCard(uidStr)) {
      bypassUntil = now + ENTRY_DELAY_MS;
      String msg = "RFID_OK|" + uidStr + "|20";
      webSocket.broadcastTXT(msg);
      Serial.println("[RFID] Akses Diterima — Entry Delay 20 detik aktif");
    } else {
      String msg = "RFID_DENIED|" + uidStr;
      webSocket.broadcastTXT(msg);
      Serial.println("[RFID] Kartu Tidak Dikenal!");
    }

    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
  }

  // 2. Cek Sensor LDR Single Zone (Pin D1)
  bool isBypassed = (now < bypassUntil);
  bool activeSensor = isLampEventDetected(PIN_LDR) || (digitalRead(FLASH_BTN) == LOW);

  if (!isBypassed && activeSensor && !prevSensor && (now - lastTriggerTime > 3000)) {
    lastTriggerTime = now;
    eventCounter++;
    String eventId = "ZONA-1-" + String(eventCounter);

    digitalWrite(LED_BUILTIN, LOW);
    String alertMsg = "TRIGGER|ZONA-1|" + eventId;
    webSocket.broadcastTXT(alertMsg);
    Serial.println("[ALERT] Intrusi Terdeteksi! Sinyal terkirim instan: " + alertMsg);
    digitalWrite(LED_BUILTIN, HIGH);
  }
  prevSensor = activeSensor;

  delay(5);
}
