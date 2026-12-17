<div align="center">

# 🛡️ JagaArea
### Real-Time (0-Delay) Single-Zone & RFID Perimeter Security System

**Sistem keamanan perimeter *edge* berlatensi nol berbasis ESP8266, WebSocket Lokal, Sensor Garis Inframerah (LDR Optical Sensing), Kontrol Akses RFID RC522, dan Web Dashboard Interaktif dengan Integrasi Bot Telegram.**

`ESP8266` • `WebSocket (Port 81)` • `mDNS` • `RFID RC522 (SPI)` • `HTML5 / Vanilla JS` • `Web Audio API` • `Telegram Bot API`

[Ringkasan Proyek](#-ringkasan--latar-belakang) • [Arsitektur](#-arsitektur--alur-kerja-sistem) • [Hardware & Pinout](#-kebutuhan-hardware--skema-pinout) • [Instalasi](#-panduan-instalasi--konfigurasi) • [Protokol WS](#-spesifikasi-protokol-websocket) • [Hasil Uji](#-hasil-pengujian--evaluasi-mvp)

</div>

---

## 📖 Ringkasan & Latar Belakang

Pengawasan keamanan pada hunian komunal (seperti rumah kos dan kontrakan) umumnya masih mengandalkan CCTV konvensional yang bersifat **pasif**—hanya merekam kejadian untuk ditinjau setelah insiden terjadi tanpa pencegahan dini (*early deterrence*). Di sisi lain, sistem alarm konvensional sering menghasilkan **alarm palsu (*false alarm*)** ketika penghuni sah melintas, sehingga perangkat kerap dimatikan dan kehilangan fungsi proteksinya.

**JagaArea** hadir sebagai solusi *edge perimeter security* berbiaya rendah dengan pemrosesan lokal **0-delay** (tanpa ketergantungan *cloud*):
* **Pencegahan Dini (*Early Prevention*):** Mendeteksi pelanggaran batas area sebelum penyusup (*trespasser*) mencapai pintu utama atau kendaraan.
* **Otentikasi Penghuni Tanpa Hambatan:** Pemindaian kartu/gantungan **RFID RC522** memberikan jeda aman (*entry delay*) selama **20 detik** bagi penghuni, lalu mengembalikan status siaga secara otomatis.
* **Respons Aktif Multi-Kanal:** Saat intrusi terdeteksi, sistem langsung menyiarkan teguran suara berbahasa Indonesia (*Text-to-Speech*), membunyikan sirine, mengambil bukti foto kamera, dan mengirimkannya ke **Telegram** lengkap dengan tombol kendali jarak jauh.

---

## ✨ Fitur Utama

| Kategori | Fitur | Deskripsi Teknis |
| :--- | :--- | :--- |
| **Deteksi & Akses** | **Optical Beam Sensing (0-Delay)** | Pembacaan sinyal digital *Active-LOW* dari modul **LDR (`D1`)** yang ditempel pada LED indikator *receiver* IR dengan *debounce* 3 detik. |
| **Deteksi & Akses** | **RFID Entry Delay (20 Detik)** | Verifikasi UID kartu/gantungan **MFRC522 (SPI)** secara lokal di ESP8266 untuk menangguhkan alarm sementara. |
| **Jaringan** | **Hybrid Wi-Fi (`WIFI_AP_STA`)** | Terhubung ke router/hotspot utama sekaligus memancarkan Access Point cadangan mandiri (`JagaArea-AP` di `192.168.4.1`). |
| **Jaringan** | **Zero-Config mDNS** | Resolusi domain lokal permanen `ws://jagaarea.local:81` tanpa perlu melacak perubahan IP DHCP. |
| **Dashboard** | **Kamera & Bukti Tangkapan** | Pengambilan *snapshot* otomatis saat intrusi atau manual dari browser, lengkap dengan *timestamp* WIB. |
| **Dashboard** | **TTS Bahasa Indonesia & Sirine** | Sintesis suara berbahasa Indonesia (suara *Gadis* / *Ardi*), preset sapaan kurir, sirine *sawtooth* Web Audio, dan pemutar MP3 kustom (*gain boost* 300%). |
| **Keamanan** | **Client-Side Credential Storage** | Token Bot Telegram dan Chat ID diinput lewat menu UI (**⚙️ Telegram**) dan disimpan terisolasi di `localStorage` browser. |

---

## 🏗️ Arsitektur & Alur Kerja Sistem

### Alur Kerja & Transmisi Data

| Tahap | Sumber Input | Proses / Logika | Output / Aksi Sistem |
| :--- | :--- | :--- | :--- |
| **1. Akuisisi Sensor** | IR Beam RX LED + Modul LDR (`D1`) | Isolasi optik (*optocoupler DIY*) membaca status berkas inframerah secara *Active-LOW* | Sinyal deteksi pemutusan garis dikirim ke ESP8266 |
| **2. Otentikasi Akses** | Kartu / Tag RFID RC522 (`SPI`) | Verifikasi UID kartu terhadap daftar `validUIDs` secara lokal | Mengaktifkan *entry delay* **20 detik** (`RFID_OK`) atau menolak (`RFID_DENIED`) |
| **3. Transmisi 0-Delay** | ESP8266 WebSocket Server (`Port 81`) | Broadcast sinyal via `ws://jagaarea.local:81` (STA) atau `ws://192.168.4.1:81` (AP) | *Dashboard* menerima sinyal `TRIGGER` dalam waktu **< 1 detik** |
| **4. Respons Aktif** | Web Dashboard (Browser) | Eksekusi otomatis saat status `INTRUDER` aktif | Jepret webcam, kirim foto + tombol ke **Telegram**, dan siarkan **TTS / Sirine** |

### Logika State Machine
1. **`ARMED` (Siaga Penuh):** Kondisi default saat perangkat menyala. Sensor LDR aktif memantau status LED indikator *receiver* IR.
2. **`BYPASS / ENTRY_DELAY` (20 Detik):** Aktif ketika kartu RFID terdaftar dipindai (`RFID_OK`). Pemutusan garis IR diabaikan selama 20 detik, lalu sistem kembali ke status `ARMED` secara otomatis.
3. **`TRIGGERED` (Intrusi Terdeteksi):** Aktif ketika garis IR terputus pada status `ARMED`. ESP8266 mengirim sinyal `TRIGGER` seketika ke seluruh *client* WebSocket yang terhubung.

---

## 🔌 Kebutuhan Hardware & Skema Pinout

### Daftar Komponen (*Bill of Materials*)
* **Mikrokontroler:** 1x ESP8266 (NodeMCU v3 / Wemos D1 Mini)
* **Sensor Perimeter:** 1x Pemancar & Penerima *Active IR Beam Sensor* + 1x Modul Sensor Cahaya LDR (Digital Output)
* **Kontrol Akses:** 1x Modul RFID Reader RC522 (13.56 MHz) + Kartu/Gantungan Tag RFID
* **Catu Daya:** Adaptor 12V + Modul Step-Down & Catu Daya USB-C PD stabil
* **Perangkat Edge Dashboard:** Laptop / PC / Tablet dengan browser modern, webcam, dan speaker aktif

### Tabel Pemetaan Pin (*Pinout*)

| Komponen | Pin Modul | Pin Board (NodeMCU / D1 Mini) | GPIO | Keterangan |
| :--- | :--- | :--- | :--- | :--- |
| **Sensor LDR** | `DO` / Signal | `D1` | `GPIO5` | Input digital (`LOW` = indikator RX menyala / garis terputus) |
| **RFID RC522** | `RST` | `D2` | `GPIO4` | Pin Reset modul RC522 |
| **RFID RC522** | `SDA` (SS) | `D4` | `GPIO2` | SPI Slave Select |
| **RFID RC522** | `SCK` | `D5` | `GPIO14` | SPI Serial Clock |
| **RFID RC522** | `MISO` | `D6` | `GPIO12` | SPI Master In Slave Out |
| **RFID RC522** | `MOSI` | `D7` | `GPIO13` | SPI Master Out Slave In |
| **Tombol Tes Fisik** | `FLASH` | `D3` | `GPIO0` | *Internal Pull-Up* untuk simulasi trigger manual |
| **Catu Daya RC522** | `3V3` & `GND` | `3V3` & `G` | - | Tegangan kerja wajib 3.3V |

> [!TIP]
> **Catatan Desain (Optical Sensing via LDR vs. Relay Internal):**
> Modul *Active IR Beam Sensor* umumnya memiliki output *dry-contact relay* yang membutuhkan suplai **12V DC stabil** dengan arus memadai untuk menggerakkan koil mekanisnya. Jika catu daya 12V mengalami penurunan tegangan (*voltage sag*), LED indikator pada unit *receiver* tetap merespons pemutusan berkas cahaya meskipun *relay* gagal menutup kontak.
> 
> Sebagai solusi *fail-safe* sekaligus isolasi optik (*optocoupler DIY*), sensor **LDR** ditempatkan menempel pada LED indikator *receiver*. Pendekatan ini memungkinkan ESP8266 membaca status sensor pada level logika **3.3V** secara akurat tanpa bergantung pada *relay* mekanis dan bebas dari risiko lonjakan tegangan balik (*back-EMF*).

> [!CAUTION]
> Modul **RFID RC522** bekerja pada level tegangan **3.3V**. Menghubungkan pin daya modul ke jalur **5V** (`VIN`/`VU`) dapat merusak chip MFRC522 secara permanen.

---

## 📂 Struktur Repositori

```text
jagarea/
├── jagaarea-esp8266-hybrid.ino   # Firmware ESP8266 (Hybrid Wi-Fi, mDNS, WebSocket :81, LDR & RFID)
├── jagaarea-dashboard.html       # Antarmuka Web Dashboard (WS Client, Webcam, TTS ID, Telegram Bot)
└── README.md                     # Dokumentasi teknis dan panduan penggunaan
```

---

## 🚀 Panduan Instalasi & Konfigurasi

### Langkah 1: Konfigurasi & Upload Firmware ESP8266
1. Buka `jagaarea-esp8266-hybrid.ino` menggunakan **Arduino IDE**.
2. Pastikan board package **ESP8266 Community** telah terpasang melalui *Boards Manager*.
3. Instal dua pustaka (*library*) berikut melalui **Library Manager**:
   * `WebSockets` oleh **Markus Sattler**
   * `MFRC522` oleh **GithubCommunity**
4. Sesuaikan kredensial jaringan dan daftar UID kartu RFID pada bagian atas file `.ino`:
   ```cpp
   // 1. Koneksi ke Wi-Fi / Hotspot Utama
   const char* WIFI_SSID = "NAMA_WIFI_ANDA";
   const char* WIFI_PASS = "PASSWORD_WIFI_ANDA";

   // 2. Access Point Cadangan Mandiri (IP Tetap: 192.168.4.1)
   const char* AP_SSID   = "JagaArea-AP";
   const char* AP_PASS   = "GANTI_PASSWORD_AP";

   // 3. Daftar UID Kartu RFID Terdaftar (Cek via Serial Monitor 115200 baud)
   String validUIDs[] = {"UID_KARTU_1", "UID_KARTU_2"};
   ```
5. Pilih board **NodeMCU 1.0 (ESP-12E Module)** atau **LOLIN(WEMOS) D1 R2 & mini**, lalu klik **Upload**.

### Langkah 2: Kalibrasi Sensor LDR & Menjalankan Web Dashboard
1. Tempelkan kepala sensor **LDR** tepat menghadap LED indikator *receiver* IR dan tutup dengan selotip hitam (*heatshrink*/isolasi) agar tidak terpengaruh cahaya matahari atau lampu sekitar.
2. Putar potensiometer pada modul LDR hingga LED indikator digital (`DO`) menyala hanya saat berkas IR terputus.
3. Buka file `jagaarea-dashboard.html` menggunakan browser modern (Chrome, Edge, atau Firefox).
4. Pastikan perangkat *dashboard* terhubung ke jaringan Wi-Fi yang sama dengan ESP8266 (atau sambungkan langsung ke SSID `JagaArea-AP`).
5. Masukkan alamat server WebSocket pada kolom header:
   * `ws://jagaarea.local:81` — jika terhubung melalui Wi-Fi utama yang mendukung mDNS.
   * `ws://192.168.4.1:81` — jika terhubung langsung ke Access Point cadangan `JagaArea-AP`.
6. Klik **🔌 Hubungkan WS** hingga lencana status berubah menjadi hijau (`● WS TERHUBUNG (0-DELAY)`), lalu klik **📷 Aktifkan Kamera**.

### Langkah 3: Integrasi Bot Telegram
1. Buat bot baru di Telegram melalui `@BotFather` dan salin **Bot Token** yang diberikan.
2. Dapatkan **Chat ID** akun pribadi atau grup Telegram Anda (misalnya melalui `@userinfobot`).
3. Pada *dashboard*, klik tombol **⚙️ Telegram** di pojok kanan atas.
4. Masukkan **Bot Token** dan **Chat ID**, lalu klik **💾 Simpan**. Kredensial akan tersimpan secara lokal di `localStorage` browser tanpa menyentuh kode sumber.

---

## 🤖 Kontrol Jarak Jauh via Telegram

Saat intrusi terdeteksi, bot akan mengirimkan foto tangkapan kamera beserta **Inline Keyboard** interaktif. Anda juga dapat mengirimkan perintah teks langsung ke bot:

| Perintah / Tombol | Aksi pada Dashboard |
| :--- | :--- |
| **🗣️ Tegur Suara** *(Tombol)* | Menyiarkan pesan teguran suara default melalui speaker *dashboard* |
| **🚨 Sirine** *(Tombol)* | Membunyikan sirine darurat frekuensi tinggi selama 1.6 detik |
| **📸 Jepret Lagi** *(Tombol)* | Mengambil foto terbaru dari kamera dan mengirimkannya ulang ke chat |
| `/jepret` | Mengambil dan mengirimkan foto kondisi terkini dari kamera |
| `/suara <pesan>` | Menyiarkan teks kustom via TTS Bahasa Indonesia (contoh: `/suara Paket harap diletakkan di rak depan`) |

---

## 📡 Spesifikasi Protokol WebSocket (Port 81)

Komunikasi *full-duplex* antara ESP8266 dan *dashboard* menggunakan format *string* ringan berpemisah karakter pipa (`|`) untuk meminimalkan *overhead* *parsing*:

| Arah | Payload Pesan | Parameter | Keterangan |
| :--- | :--- | :--- | :--- |
| `ESP → Web` | `STATUS\|<detik>` | `<detik>`: Integer sisa waktu | Sinkronisasi sisa waktu *entry delay* saat *client* baru terhubung |
| `ESP → Web` | `TRIGGER\|ZONA-1\|<id>` | `<id>`: ID unik kejadian | Sinyal intrusi instan saat berkas IR terputus di luar masa jeda |
| `ESP → Web` | `RFID_OK\|<uid>\|20` | `<uid>`: Hex UID kartu | Kartu terdaftar dipindai; mengaktifkan *entry delay* 20 detik |
| `ESP → Web` | `RFID_DENIED\|<uid>` | `<uid>`: Hex UID kartu | Kartu tidak terdaftar dipindai pada pembaca RC522 |
| `ESP → Web` | `RESET_OK` | - | Konfirmasi pembatalan *entry delay* oleh mikrokontroler |
| `Web → ESP` | `RESET` | - | Memaksa sistem kembali ke status siaga dari *dashboard* |

---

## 📊 Hasil Pengujian & Evaluasi MVP

Pengujian fungsional dilakukan pada prototipe MVP untuk mengevaluasi keandalan deteksi, kecepatan transmisi lokal, dan akurasi *bypass* penghuni:

| Parameter Pengujian | Metode Uji | Hasil Pengukuran | Status |
| :--- | :--- | :--- | :--- |
| **Keandalan Trigger Sensor** | 10x pemutusan berkas IR berturut-turut | **100%** (10/10 terdeteksi) | ✅ Lulus |
| **Waktu Respons Alarm** | Pengukuran jeda potong berkas hingga notifikasi WS | **< 1 detik** (0-delay lokal) | ✅ Lulus |
| **Bypass Akses Penghuni** | Tap kartu RFID terdaftar lalu melintasi sensor | Jeda **20 detik** aktif & siaga otomatis | ✅ Lulus |
| **Integrasi End-to-End** | Trigger → Webcam Snapshot → TTS ID → Telegram Bot | Seluruh modul berjalan sinkron | ✅ Lulus |

---

## 🛠️ Troubleshooting

| Kendala | Kemungkinan Penyebab | Solusi |
| :--- | :--- | :--- |
| **Sensor LDR memicu alarm palsu (*false trigger*)** | Cahaya lingkungan bocor masuk ke kepala sensor LDR | Tutup rapat kepala LDR dan LED indikator RX menggunakan isolasi hitam, lalu kalibrasi ulang potensiometer modul LDR. |
| **`ws://jagaarea.local:81` gagal terhubung** | Perangkat/jaringan tidak mendukung resolusi mDNS | Hubungkan perangkat ke Wi-Fi `JagaArea-AP` dan gunakan alamat `ws://192.168.4.1:81`, atau cek IP STA di Serial Monitor. |
| **RFID RC522 tidak membaca kartu** | Kabel SPI longgar atau pin daya terhubung ke 5V | Periksa koneksi pin `D2, D4, D5, D6, D7` dan pastikan pin `3.3V` RC522 terhubung ke pin `3V3` ESP8266. |
| **Suara TTS tidak keluar otomatis** | Kebijakan *autoplay* audio pada browser modern | Klik di area kosong mana pun pada halaman *dashboard* minimal satu kali setelah membuka halaman untuk mengizinkan pemutaran audio. |
| **Foto gagal terkirim ke Telegram** | Bot Token salah, Chat ID keliru, atau kamera belum aktif | Pastikan tombol **📷 Aktifkan Kamera** sudah diklik dan periksa kembali Token/Chat ID pada menu **⚙️ Telegram**. |

---

## 🗺️ Roadmap Pengembangan

* [ ] **Ekspansi Multi-Zona:** Dukungan pemantauan serentak untuk pagar utama, lorong samping, dan area bukaan atap dalam satu *dashboard*.
* [ ] **Casing Outdoor Tahan Cuaca (IP65):** Desain wadah pelindung yang ringkas dan tersamar untuk penempatan luar ruangan jangka panjang.
* [ ] **Catu Daya Cadangan (UPS / Baterai):** Integrasi baterai cadangan agar sistem tetap beroperasi saat listrik padam.
* [ ] **Auto-Scan IP Lokal:** Pemindaian otomatis alamat perangkat ESP8266 di jaringan lokal tanpa konfigurasi alamat manual.
