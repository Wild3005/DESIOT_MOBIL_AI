// #include <desiot_mobil_non_timeseries_inferencing.h>
#include <DESIOT_100m_inferencing.h> // Pastikan file ini ada
#include <Arduino.h>
#include <BluetoothSerial.h> // Library untuk Bluetooth Serial
#include <string.h>

// =======================================================
//                   1. DEFINISI BLUETOOTH & PIN
// =======================================================

// Objek Bluetooth Serial & Nama Perangkat
BluetoothSerial SerialBT;
const char* BLUETOOTH_DEVICE_NAME = "WILD_GET_EI_ROBOT"; 

// --- PIN MOTOR (Driver L298N) ---
#define pwmmotor1_1 12 // Kaki IN1/Motor Kiri 1
#define pwmmotor1_2 14 // Kaki IN2/Motor Kiri 2
#define pwmmotor2_1 26 // Kaki IN3/Motor Kanan 1
#define pwmmotor2_2 27 // Kaki IN4/Motor Kanan 2

// --- PIN SENSOR ULTRASONIK ---
#define SONIC_TRIG_PIN_1 19
#define SONIC_ECHO_PIN_1 23
#define SONIC_TRIG_PIN_2 4
#define SONIC_ECHO_PIN_2 18
#define SONIC_TRIG_PIN_3 15
#define SONIC_ECHO_PIN_3 5
#define SONIC_TRIG_PIN_4 25
#define SONIC_ECHO_PIN_4 13
#define SONIC_TRIG_PIN_5 32
#define SONIC_ECHO_PIN_5 33

// --- DEFINISI MODEL EDGE IMPULSE ---
#define FEATURES_COUNT 5 
const char* ACTION_LABELS[] = {"Straight", "TurnLeft", "TurnRight", "TurnRight2"}; 
#define LABELS_COUNT (sizeof(ACTION_LABELS) / sizeof(ACTION_LABELS[0]))

// Buffer Global untuk menyimpan hasil pembacaan sensor
float features[FEATURES_COUNT];

// =======================================================
// Deklarasi global
// =======================================================
// KODE BARU: Menggunakan char untuk mode (8=Manual, 9=Auto)
// Catatan: Gunakan char '0' hingga '9' untuk kontrol manual dan mode switch
char STATE_MODE = '8'; // '8' = Manual, '9' = Autonomous 
float MAX_RANGE = 100.0;
static char current_motor_cmd = '0'; // Status perintah motor terakhir ('1'-'4' atau '0' untuk Idle)

// =======================================================
//                   2. FUNGSI KONTROL MOTOR
// =======================================================

void Forward(){
  digitalWrite(pwmmotor1_1, LOW);
  digitalWrite(pwmmotor1_2, HIGH);
  digitalWrite(pwmmotor2_1, LOW);
  digitalWrite(pwmmotor2_2, HIGH);
}

void Backward(){
  digitalWrite(pwmmotor1_1, HIGH);
  digitalWrite(pwmmotor1_2, LOW);
  digitalWrite(pwmmotor2_1, HIGH);
  digitalWrite(pwmmotor2_2, LOW);
}

void TurnLeft(){
  digitalWrite(pwmmotor1_1, HIGH);
  digitalWrite(pwmmotor1_2, LOW);
  digitalWrite(pwmmotor2_1, LOW);
  digitalWrite(pwmmotor2_2, HIGH);
}

void TurnRight(){
  digitalWrite(pwmmotor1_1, LOW);
  digitalWrite(pwmmotor1_2, HIGH);
  digitalWrite(pwmmotor2_1, HIGH);
  digitalWrite(pwmmotor2_2, LOW);
}

void Idle(){
  digitalWrite(pwmmotor1_1, LOW);
  digitalWrite(pwmmotor1_2, LOW);
  digitalWrite(pwmmotor2_1, LOW);
  digitalWrite(pwmmotor2_2, LOW);
}


// =======================================================
//                   3. FUNGSI PEMBACAAN SENSOR
// =======================================================

float read_single_sensor(int trig_pin, int echo_pin, float max_range) {
  digitalWrite(trig_pin, LOW);
  delayMicroseconds(2);
  digitalWrite(trig_pin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig_pin, LOW);

  long duration = pulseIn(echo_pin, HIGH, 30000); 

  float distance = (duration * 0.0343) / 2;
  
  if (distance <= 0) return max_range;   
  if (distance > max_range) return max_range;

  return distance;
}


void read_sensor_data() {
  features[0] = read_single_sensor(SONIC_TRIG_PIN_1, SONIC_ECHO_PIN_1, MAX_RANGE); // S1
  features[1] = read_single_sensor(SONIC_TRIG_PIN_2, SONIC_ECHO_PIN_2, MAX_RANGE); // S2
  features[2] = read_single_sensor(SONIC_TRIG_PIN_3, SONIC_ECHO_PIN_3, MAX_RANGE); // S3
  features[3] = read_single_sensor(SONIC_TRIG_PIN_4, SONIC_ECHO_PIN_4, MAX_RANGE); // S4
  features[4] = read_single_sensor(SONIC_TRIG_PIN_5, SONIC_ECHO_PIN_5, MAX_RANGE); // S5
}

// =======================================================
//                   4. FUNGSI KONTROL AKSI AI
// =======================================================

void execute_action(const char* predicted_action) {
    
    Serial.print("-> Aksi Dijalankan: ");
    Serial.println(predicted_action);

    if((strcmp(predicted_action, "Straight") == 0) && features[2] < 10.0){
      TurnRight();
    }
    else if (strcmp(predicted_action, "Straight") == 0) { 
        Forward();
    }
    else if (strcmp(predicted_action, "TurnLeft") == 0) {
        TurnLeft();
    }
    else if (strcmp(predicted_action, "TurnRight") == 0) {
        TurnRight();
    }
    else if (strcmp(predicted_action, "TurnRight2") == 0) { 
        TurnRight(); 
    }
    else { 
        Idle();
    }
}


// =======================================================
//                   5. SETUP
// =======================================================

void setup() {
  Serial.begin(115200);
  // Nama Bluetooth diubah sesuai kode lama Anda: "Wild123"
  SerialBT.begin(BLUETOOTH_DEVICE_NAME); 
  delay(1000); 
  Serial.println("Inisialisasi Sistem AI Robot...");
  Serial.print("Nama Bluetooth: ");
  Serial.println(BLUETOOTH_DEVICE_NAME);
  
  // Inisialisasi pin motor
  pinMode(pwmmotor1_1, OUTPUT);
  pinMode(pwmmotor1_2, OUTPUT);
  pinMode(pwmmotor2_1, OUTPUT);
  pinMode(pwmmotor2_2, OUTPUT);

  Idle(); // Pastikan motor berhenti saat start

  // Inisialisasi pin sensor
  pinMode(SONIC_TRIG_PIN_1, OUTPUT);
  pinMode(SONIC_ECHO_PIN_1, INPUT);
  pinMode(SONIC_TRIG_PIN_2, OUTPUT);
  pinMode(SONIC_ECHO_PIN_2, INPUT);
  pinMode(SONIC_TRIG_PIN_3, OUTPUT);
  pinMode(SONIC_ECHO_PIN_3, INPUT);
  pinMode(SONIC_TRIG_PIN_4, OUTPUT);
  pinMode(SONIC_ECHO_PIN_4, INPUT);
  pinMode(SONIC_TRIG_PIN_5, OUTPUT);
  pinMode(SONIC_ECHO_PIN_5, INPUT);

  Serial.println("Sistem Siap. Mode Awal: Manual (8).");
}


// =======================================================
//                   6. FUNGSI MODE
// =======================================================

/**
 * @brief Mode Manual: Hanya menjalankan aksi motor berdasarkan current_motor_cmd
 */
void MANUAL_EXECUTION(){
  // maju = 1, mundur = 2, belok kanan = 3, belok kiri = 4, idle = 0
  if(current_motor_cmd == '1'){
    Forward();
  }else if(current_motor_cmd == '2'){
    Backward();
  }else if(current_motor_cmd == '3'){
    TurnRight();
  }else if(current_motor_cmd == '4'){
    TurnLeft();
  }else{
    Idle();
  }
}

/**
 * @brief Mode Autonomous: Menjalankan inferensi Edge Impulse
 */
void AUTONOMOUS_MODE (){
  // 1. Baca data sensor
  read_sensor_data();

  // 2. Siapkan dan jalankan inferensi
  ei_impulse_result_t result = { 0 };
  ei::signal_t signal;
  
  if (ei::numpy::signal_from_buffer(features, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal) != 0) {
    // Serial.println("Gagal membuat signal!");
    delay(100);
    return;
  }

  EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);

  if (res != EI_IMPULSE_OK) {
    // Serial.println("Inferensi Gagal!");
    return;
  }
  
  // 3. Proses Hasil Prediksi
  float max_score = 0;
  int predicted_class_index = -1;
  const float CONFIDENCE_THRESHOLD = 0.7; 
  const char* predicted_action = "Uncertain";

  for (size_t i = 0; i < LABELS_COUNT; i++) {
    float current_score = result.classification[i].value;
    
    if (current_score > max_score) {
      max_score = current_score;
      predicted_class_index = i;
    }
  }

  // 4. Tentukan Aksi Diprediksi dan Eksekusi Motor
  if (predicted_class_index != -1 && max_score >= CONFIDENCE_THRESHOLD) {
    predicted_action = ACTION_LABELS[predicted_class_index];
  }
  
  execute_action(predicted_action); // Panggil fungsi yang mengontrol motor

  // 5. KIRIM DATA MENTAH DAN AKSI VIA BLUETOOTH SERIAL (Monitoring)
  if (SerialBT.hasClient()) {
      SerialBT.println(predicted_action);
  }
  
  delay(100); // Batas kecepatan inferensi
}

/**
 * @brief Menangani semua perintah 1-karakter dari Bluetooth (Mode & Motor)
 */
void handle_char_command() {
  if (SerialBT.available()) {
    char cmd = SerialBT.read();
    
    // Perintah Mode Switch ('8' atau '9')
    if (cmd == '8' || cmd == '9') {
        STATE_MODE = cmd;
        current_motor_cmd = '0'; // Reset motor saat ganti mode
        Idle();
        Serial.print(">>> MODE SWITCHED: ");
        Serial.println(cmd == '8' ? "MANUAL" : "AUTONOMOUS");
        return; // Keluar setelah memproses mode
    }

    // Perintah Kontrol Motor ('1' - '4') HANYA di Mode Manual
    if (STATE_MODE == '8') {
        Serial.print("BT Data (Manual): ");
        Serial.println(cmd);

        // --- Logika Toggle Motor (Seperti kode kedua Anda) ---
        if(current_motor_cmd == cmd){
            current_motor_cmd = '0'; // Stop jika tombol yang sama ditekan lagi
        } else {
            // Hanya izinkan perintah motor yang valid (1, 2, 3, 4)
            if (cmd >= '1' && cmd <= '4') {
                current_motor_cmd = cmd; 
            } else {
                current_motor_cmd = '0'; // Jika karakter tidak valid, set Idle
            }
        }
    }
    // Jika di mode Autonomous, perintah motor (1-4) diabaikan
  }
}

// =======================================================
//                   7. LOOP UTAMA
// =======================================================


void loop() {
  
  // SELALU CEK DATA BLUETOOTH DI AWAL LOOP
  handle_char_command();

  switch (STATE_MODE)
  {
  case '8': // Mode Manual
    MANUAL_EXECUTION();
    break;
  
  case '9': // Mode Autonomous
    AUTONOMOUS_MODE();
    break;
  }
}