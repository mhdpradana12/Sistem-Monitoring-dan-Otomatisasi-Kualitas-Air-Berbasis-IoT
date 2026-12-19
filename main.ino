/*************************************************************
 
   You’ll need:
   - Blynk IoT app (download from App Store or Google Play)
   - ESP32 board
   - Decide how to connect to Blynk
     (USB, Ethernet, Wi-Fi, Bluetooth, ...)

  There is a bunch of great example sketches included to show you how to get
  started. Think of them as LEGO bricks  and combine them as you wish.
  For example, take the Ethernet Shield sketch and combine it with the
  Servo example, or choose a USB sketch and add a code from SendData
  example.
 *************************************************************/

/* Fill-in information from Blynk Device Info here */
#define BLYNK_TEMPLATE_ID           "..."
#define BLYNK_TEMPLATE_NAME         "..."
#define BLYNK_AUTH_TOKEN            "..."

/* Comment this out to disable prints and save space */
#define BLYNK_PRINT Serial

//Menambahkan Library
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Your WiFi credentials.
// Set password to "" for open networks.
char ssid[] = "...";
char pass[] = "...";

//Deklarasi Variabel Pin 
const int TEMPERATURE_PIN = 27; // Sensor Suhu DS18B20
const int TURBIDITY_PIN = 33; // Sensor Turbidity SEN0189 (ADC1, aman dipakai bareng WiFi)
const int PH_PIN  = 32; // Sensor pH 4502c (ADC1, aman dipakai bareng WiFi)
const int PUMP_PIN = 5; // Relay IN1 (Pompa Air)
const int HEATER_PIN = 4; // Relay IN2 (Heater)
const int FAN_PIN = 2; // Relay IN3 (Kipas)
// [FIX] BUZZER_PIN sebelumnya dipakai tapi tidak pernah dideklarasikan (error compile).
// TODO: ganti 23 dengan pin buzzer yang sebenarnya di rangkaian lo.
const int BUZZER_PIN = 23; // Buzzer (alarm pH)

// Catatan: relay di program ini aktif LOW (LOW = nyala, HIGH = mati)
bool manualMode = false; //Variable Kontrol Manual (true = otomatisasi dimatikan)

//Konfigurasi Sensor DS18B20
OneWire oneWire(TEMPERATURE_PIN);
DallasTemperature sensors(&oneWire);
float TEMPERATURE;

//Konfigurasi Sensor pH 4502c
int ADC_PH;
double VOLTAGE_PH;
float RESULT_PH = 0;
float PH_STEP;
float PH4;
float PH7;

//Konfigurasi Sensor Turbidity SEN0189
int ADC_TURBIDITY;
double VOLTAGE_TURBIDITY;
float NTU_TURBIDITY;

// Konversi nilai ADC ke NTU dengan interpolasi linear:
// ADC 1600 (air bersih) -> 0 NTU, ADC 700 (air keruh) -> 100 NTU
float convertToNTU (int ADC_TURBIDITY) {
  int ADC_CLEAN = 1600;
  int ADC_DIRTY = 700;
  float ntu = (ADC_TURBIDITY - ADC_CLEAN) * (100.0 / (ADC_DIRTY - ADC_CLEAN));
  return ntu;
}

// Konfigurasi Notifikasi ke Blynk
// Menyimpan nilai terakhir supaya aksi/notifikasi hanya dijalankan saat nilai berubah
float PREVIOUS_TEMPERATURE = 0.0;
float PREVIOUS_TURBIDITY = 0.0;
float PREVIOUS_PH = 0.0;

BlynkTimer timer; //Mengatur time Blynk

//Fungsi Mengirim Data Sensor ke Blynk (dipanggil tiap 2 detik oleh timer)
void send_sensor() 
{
  Blynk.virtualWrite(V1, TEMPERATURE);          // V1 = suhu
  Blynk.virtualWrite(V2, NTU_TURBIDITY);        // V2 = kekeruhan
  Blynk.virtualWrite(V3, String(RESULT_PH, 1)); // V3 = pH (1 angka di belakang koma)
}

void setup()
{
  // Debug console
  Serial.begin(9600);
  
  sensors.begin();

  pinMode(TURBIDITY_PIN, INPUT);
  pinMode(PH_PIN, INPUT);

  pinMode(PUMP_PIN, OUTPUT);
  pinMode(HEATER_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT); // [FIX] pinMode buzzer sebelumnya tidak ada

  // [FIX] Pastikan semua relay MATI (HIGH) dan buzzer diam saat boot.
  // Sebelumnya pin dibiarkan default (LOW) sehingga relay aktif-LOW sempat menyala.
  digitalWrite(PUMP_PIN, HIGH);
  digitalWrite(HEATER_PIN, HIGH);
  digitalWrite(FAN_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);
  
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // [FIX] virtualWrite dipindah ke SETELAH Blynk.begin (sebelumnya dipanggil saat belum
  // terkoneksi sehingga tidak terkirim). Nilainya juga diubah ke 0 supaya tombol manual
  // di app tampil OFF, sesuai kondisi relay yang mati dan mode otomatis.
  Blynk.virtualWrite(V4, 0);
  Blynk.virtualWrite(V5, 0);
  Blynk.virtualWrite(V6, 0);

  timer.setInterval(2000L, send_sensor); 
  // You can also specify server:
  //Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass, "blynk.cloud", 80);
  //Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass, IPAddress(192,168,1,100), 8080);
}

void loop()
{
  Blynk.run();

  // ---------- Program Sensor DS18B20 (suhu) ----------
  sensors.requestTemperatures();
  TEMPERATURE = sensors.getTempCByIndex(0);
  Serial.print("Suhu: ");
  Serial.print(TEMPERATURE);
  Serial.println(" C");

  // [FIX] Jika sensor terlepas, library mengembalikan -127. Nilai ini jangan diproses
  // otomatisasi, kalau tidak dianggap "suhu rendah" dan heater menyala terus.
  if (!manualMode && TEMPERATURE != DEVICE_DISCONNECTED_C) {
    if (TEMPERATURE != PREVIOUS_TEMPERATURE) {
      PREVIOUS_TEMPERATURE = TEMPERATURE;
      if (TEMPERATURE < 25.0) {
        // Suhu terlalu dingin: heater ON, kipas OFF
        Blynk.logEvent("suhu_air", String(" Rendah! Tº: ") + String(TEMPERATURE) + String(" ºC"));
        digitalWrite(HEATER_PIN, LOW);
        digitalWrite(FAN_PIN, HIGH);
      } else if (TEMPERATURE > 30.0) {
        // Suhu terlalu panas: kipas ON, heater OFF
        Blynk.logEvent("suhu_air", String(" Tinggi! Tº: ") + String(TEMPERATURE) + String(" ºC"));
        digitalWrite(FAN_PIN, LOW);
        digitalWrite(HEATER_PIN, HIGH);
      } else {
        // Suhu normal (25-30 C): heater dan kipas OFF
        digitalWrite(HEATER_PIN, HIGH);
        digitalWrite(FAN_PIN, HIGH);
      }
    }
  }
 
  // ---------- Program Sensor pH 4502c ----------
  ADC_PH = analogRead(PH_PIN);
  // Tegangan hasil kalibrasi pada larutan buffer pH 4 dan pH 7
  PH4 = 3.1;
  PH7 = 2.75;
  //PH9 = 2.4;
  VOLTAGE_PH = 5 / 4095.0 * ADC_PH;   // ADC 12-bit -> tegangan
  PH_STEP = (PH4 - PH7) / 3;          // perubahan tegangan per 1 pH
  //PH_STEP = (PH9 - PH4) / 5;
  RESULT_PH = 7.00 + ((PH7 - VOLTAGE_PH) / PH_STEP);
  //RESULT_PH = 4.00 + ((PH9 - VOLTAGE_PH) / PH_STEP);
  // Serial.print("Nilai ADC pH: ");
  // Serial.println(ADC_PH);
  // Serial.print("Nilai Voltage pH: ");
  // Serial.println(VOLTAGE_PH);
  Serial.print("Nilai pH: ");
  Serial.println(RESULT_PH);

  // CATATAN: bagian ini ikut berhenti saat manualMode aktif (notifikasi dan buzzer mati).
  // Tidak gue ubah karena belum jelas ini disengaja atau tidak.
  if (!manualMode) {
    if (RESULT_PH != PREVIOUS_PH) {
      PREVIOUS_PH = RESULT_PH;
      if (RESULT_PH < 6.0) {
        // pH terlalu asam: notifikasi + buzzer bunyi
        Blynk.logEvent("keasaman_air", String(" Rendah! pH: ") + String(RESULT_PH));
        digitalWrite(BUZZER_PIN, HIGH);
      } else if (RESULT_PH > 8.1){
        // pH terlalu basa: notifikasi + buzzer bunyi
        Blynk.logEvent("keasaman_air", String(" Tinggi! pH: ") + String(RESULT_PH));
        digitalWrite(BUZZER_PIN, HIGH);
      } else {
        // pH normal (6.0-8.1): buzzer diam
        digitalWrite(BUZZER_PIN, LOW);
      }
    }
  }

  // ---------- Program Sensor Turbidity SEN0189 ----------
  ADC_TURBIDITY = analogRead(TURBIDITY_PIN);
  // [FIX] ESP32 ADC 12-bit (0-4095), sebelumnya dibagi 1024 (resolusi Arduino Uno)
  VOLTAGE_TURBIDITY = 3.3 / 4095.0 * ADC_TURBIDITY;
  NTU_TURBIDITY = convertToNTU(ADC_TURBIDITY);
  // Serial.print("ADC Turbidity: ");
  // Serial.println(ADC_TURBIDITY);
  // Serial.print("Voltage Turbidity: ");
  // Serial.println(VOLTAGE_TURBIDITY);
  Serial.print("Kekeruhan NTU: ");
  Serial.println(NTU_TURBIDITY);

  if (!manualMode) {
    if (NTU_TURBIDITY != PREVIOUS_TURBIDITY) {
      PREVIOUS_TURBIDITY = NTU_TURBIDITY; // Menyimpan nilai kekeruhan saat ini sebagai kekeruhan sebelumnya
      // Memberikan notifikasi jika kualitas air keruh 
      if (NTU_TURBIDITY > 50.0) {
        // Air keruh: kirim notifikasi dan nyalakan pompa
        Blynk.logEvent("keruh_air", String(" Keruh! NTU: ") + String(NTU_TURBIDITY));
        digitalWrite(PUMP_PIN, LOW);
      } else {
        // Air cukup jernih: matikan pompa
        digitalWrite(PUMP_PIN, HIGH);
      }
    }
  }

  timer.run();
  // You can inject your own code or combine it with other sketches.
  // Check other examples on how to communicate with Blynk. Remember
  // to avoid delay() function!
}

// V1-V3 dipakai untuk KIRIM data sensor (lewat send_sensor), bukan menerima.
// Handler V1-V3 di bawah tidak melakukan apa-apa (nilainya tidak dipakai).
BLYNK_WRITE(V1) {
  int value = param.asInt(); // Menerima data tombol dari virtual pin V1
}

BLYNK_WRITE(V2) {
  int value = param.asInt(); // Menerima data tombol dari virtual pin V2
}

BLYNK_WRITE(V3) {
  float value = param.asFloat(); // Menerima data tombol dari virtual pin V3
}

// V4 = tombol manual Pompa. 1 = pompa ON manual, 0 = kembali ke otomatis
BLYNK_WRITE(V4) {
  int value = param.asInt();
  if (value == 1) {
    manualMode = true;
    digitalWrite(PUMP_PIN, LOW);   // Pompa ON
  } else {
    manualMode = false;
    digitalWrite(PUMP_PIN, HIGH);  // [FIX] Pompa dimatikan saat tombol OFF (sebelumnya tetap menyala)
  }
}

// V5 = tombol manual Heater
BLYNK_WRITE(V5) {
  int value = param.asInt();
  if (value == 1) {
    manualMode = true;
    digitalWrite(HEATER_PIN, LOW);  // Heater ON
  } else {
    manualMode = false;
    digitalWrite(HEATER_PIN, HIGH); // [FIX] Heater dimatikan saat tombol OFF
  }
}

// V6 = tombol manual Kipas
BLYNK_WRITE(V6) {
  int value = param.asInt();
  if (value == 1) {
    manualMode = true;
    digitalWrite(FAN_PIN, LOW);     // Kipas ON
  } else {
    manualMode = false;
    digitalWrite(FAN_PIN, HIGH);    // [FIX] Kipas dimatikan saat tombol OFF
  }
}
