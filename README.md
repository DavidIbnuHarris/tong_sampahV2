# Tong Sampah Otomatis (ESP32)

Tutup terbuka otomatis saat ada tangan. Telegram memberi tahu saat tong penuh, dan bisa dipakai untuk mengontrol tong lewat menu dan tombol shortcut.

## Cara pakai (Arduino IDE)

1. Taruh seluruh folder `tong_sampah` di folder Sketchbook. Nama folder harus sama dengan `tong_sampah.ino`.
2. Install library lewat Library Manager:
   - **ESP32Servo**
   - **ArduinoJson** (versi 7.x)
3. **Buat token Telegram baru** di @BotFather (`/revoke`, lalu `/token`) jika token lama pernah bocor.
4. Isi `secrets.h`: WiFi, token, dan chat id.
5. Upload. Buka Serial Monitor 115200 untuk melihat log.
6. Di Telegram, kirim `/start` ke bot kamu.

## Menu Telegram

| Perintah / tombol | Fungsi |
|---|---|
| `/start` | Salam + tombol shortcut permanen + menu utama |
| `/menu` | Menu utama (tombol di dalam pesan) |
| `/status` (📊) | Status tutup, mode, kapasitas, WiFi, lama menyala, memori |
| `/kapasitas` (🗑️) | Bar persen isi tong dan jarak sampah |
| `/buka` (🔓) | Buka tutup dan tahan terbuka (menutup sendiri setelah 5 menit) |
| `/tutup` (🔒) | Tutup sekarang |
| `/pengaturan` (⚙️) | Mode otomatis, notifikasi "dikosongkan", lama tahan buka |
| `/wifi` | Nama jaringan, sinyal, IP |
| `/tes` | Tes bahwa bot bisa membalas |
| `/bantuan` (❓) | Daftar perintah |

Hanya chat dengan `TELEGRAM_CHAT_ID` yang bisa mengontrol. Pengaturan disimpan di flash dan bertahan setelah mati lampu.

## Struktur file

| File | Tugas |
|---|---|
| `tong_sampah.ino` | Alur utama (setup + loop), hanya merangkai modul |
| `config.h` | Semua angka yang bisa disetel: pin, jarak, waktu, retry |
| `secrets.h` | WiFi dan token (masuk `.gitignore`) |
| `pengaturan.*` | Pengaturan yang bisa diubah lewat Telegram (disimpan di flash) |
| `ultrasonik.*` | Driver HC-SR04 |
| `deteksi_tangan.*` | Sensor luar menjadi "ada tangan / tidak" |
| `servo_tutup.*` | Servo 180° bergerak bertahap + state machine buka/tutup + perintah manual |
| `kapasitas.*` | Sensor dalam menjadi penuh/kosong, anti-spam notifikasi |
| `wifi_manager.*` | WiFi tahan putus |
| `telegram_client.*` | Panggil Bot API Telegram (HTTPS + JSON) |
| `bot.*` | Menu, tombol shortcut, dan penanganan perintah |
| `notifier.*` | Antrean notifikasi + polling bot di task terpisah (core 0) |

Menambah jenis notifikasi baru: tambah satu nilai di `enum class Peristiwa` (`notifier.h`) dan satu `case` di `buatPesan()` (`notifier.cpp`).
Menambah perintah bot baru: tambah satu cabang di `tanganiPesan()` (`bot.cpp`) dan, jika perlu, satu baris di `daftarkanPerintah()`.

## Penyetelan cepat (semua di `config.h`)

- Tutup kurang terbuka lebar: naikkan `SERVO_SUDUT_BUKA` (mis. 100 atau 120).
- Tutup terlalu cepat/lambat: ubah `SERVO_LANGKAH_DERAJAT` dan `SERVO_LANGKAH_MS`.
- Servo berdengung saat diam: set `SERVO_LEPAS_SAAT_DIAM = true`.
- Tangan sulit terdeteksi atau terlalu sensitif: ubah `JARAK_TANGAN_CM`.
- Tong penuh tidak terdeteksi: ukur jarak saat penuh di Serial Monitor, lalu sesuaikan `JARAK_PENUH_CM`.
- Persen kapasitas tidak akurat: isi `TINGGI_TONG_CM` dengan jarak sensor dalam saat tong kosong.
- Tong sangat dalam sehingga saat kosong "tidak ada pantulan": set `KOSONG_JIKA_TIDAK_ADA_PANTULAN = true`.
- Perintah Telegram terasa lambat: kecilkan `BOT_LONGPOLL_DETIK`.

## Catatan perangkat keras

- **Servo**: jangan ambil daya dari pin 3V3 ESP32. Pakai 5V yang cukup arus (min. 1 A), sambungkan GND-nya dengan GND ESP32, dan pasang kapasitor 470-1000 µF di dekat servo.
- **HC-SR04**: pin ECHO mengeluarkan 5 V, sedangkan pin ESP32 hanya toleran 3,3 V. Pasang pembagi tegangan (mis. 1 kΩ dan 2 kΩ) atau gunakan HC-SR04 versi 3,3 V.
- **Keamanan**: kode memakai `client.setInsecure()` (tidak memverifikasi sertifikat). Untuk proyek ini sudah wajar; jika ingin lebih ketat, ganti dengan `client.setCACert(...)` di `telegram_client.cpp`.
