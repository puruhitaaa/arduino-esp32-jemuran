#define BLYNK_TEMPLATE_ID "TEMPLATE_ID_ANDA"
#define BLYNK_TEMPLATE_NAME "NAMA_TEMPLATE_ANDA"
#define BLYNK_AUTH_TOKEN "AUTH_TOKEN_ANDA"




#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>


// --- KREDENSIAL WIFI ---
char ssid[] = "******";
char pass[] = "******";


Servo jemuranServo;
BlynkTimer timer; // Menggantikan delay() agar Blynk tidak terputus


// --- KONFIGURASI PIN ---
const int pinSensorCahaya = 2;
const int pinSensorHujan = 4;
const int pinServo = 13;


// Variabel status awal
bool modeAuto = true; // Default: Sistem berjalan otomatis


void setup() {
  Serial.begin(115200);


  pinMode(pinSensorCahaya, INPUT);
  pinMode(pinSensorHujan, INPUT);
  jemuranServo.attach(pinServo);
 
  jemuranServo.write(0); // Posisi awal terbuka


  // Memulai koneksi ke WiFi dan Server Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);


  // Menjalankan fungsi bacaSensorDanLogika setiap 1 detik (1000 ms)
  timer.setInterval(1000L, bacaSensorDanLogika);
}


// --- FUNGSI KONTROL BLYNK ---


// Membaca input dari Tombol V0 di Blynk (Mode Auto/Manual)
BLYNK_WRITE(V0) {
  modeAuto = param.asInt();
  Serial.print("Mode Otomatis: ");
  Serial.println(modeAuto ? "AKTIF" : "MATI (Manual)");
}


// Membaca input dari Tombol V1 di Blynk (Kontrol Atap)
BLYNK_WRITE(V1) {
  int tombolManual = param.asInt(); // 1 = Tutup, 0 = Buka
 
  // Hanya bisa dikontrol jika Mode Auto sedang dimatikan
  if (!modeAuto) {
    if (tombolManual == 1) {
      Serial.println("Manual: Menutup jemuran...");
      jemuranServo.write(90);
    } else {
      Serial.println("Manual: Membuka jemuran...");
      jemuranServo.write(0);
    }
  }
}


// --- FUNGSI SENSOR & LOGIKA UTAMA ---
void bacaSensorDanLogika() {
  int statusHujan = digitalRead(pinSensorHujan);
  int statusCahaya = digitalRead(pinSensorCahaya);


  // --- LOG DIAGNOSTIK KE SERIAL MONITOR ---
  Serial.print("[LOG] Mode Auto: ");
  Serial.print(modeAuto ? "ON" : "OFF");
 
  Serial.print(" | Sensor Hujan: ");
  Serial.print(statusHujan);
  Serial.print(statusHujan == LOW ? " (Terdeteksi Hujan)" : " (Kering)");
 
  Serial.print(" | Sensor Cahaya: ");
  Serial.print(statusCahaya);
  Serial.print(statusCahaya == LOW ? " (Terang)" : " (Gelap)");
  // ----------------------------------------


  // Menyiapkan teks untuk dikirim ke Blynk
  String teksHujan = (statusHujan == LOW) ? "Hujan Turun!" : "Cerah/Aman";
  String teksCahaya = (statusCahaya == LOW) ? "Terang" : "Mendung/Gelap";


  // Mengirim data statistik ke layar Blynk (V2 dan V3)
  Blynk.virtualWrite(V2, teksHujan);
  Blynk.virtualWrite(V3, teksCahaya);


  // Jika Mode Otomatis Aktif, jalankan logika sensor
  if (modeAuto) {
    if (statusHujan == LOW) {
      // Hujan turun
      Serial.println(" => AKSI: Tutup Atap (Hujan)");
      jemuranServo.write(90);
      Blynk.virtualWrite(V1, 1); // Sinkronkan visual tombol di Blynk ke mode "Tutup"
     
    } else if (statusHujan == HIGH && statusCahaya == HIGH) {
      // Mendung/Gelap tapi tidak hujan
      Serial.println(" => AKSI: Tutup Atap (Mendung)");
      jemuranServo.write(90);
      Blynk.virtualWrite(V1, 1);
     
    } else {
      // Aman dan Terang
      Serial.println(" => AKSI: Buka Atap (Aman)");
      jemuranServo.write(0);
      Blynk.virtualWrite(V1, 0); // Sinkronkan visual tombol di Blynk ke mode "Buka"
    }
  } else {
    Serial.println(" => AKSI: Diabaikan (Mode Manual Sedang Aktif)");
  }
}


void loop() {
  // Hanya jalankan Blynk dan Timer. DILARANG menggunakan delay() di sini.
  Blynk.run();
  timer.run();
}
