// LIBRARIES
#include <Wire.h>
#include <SPI.h>
#include <RF24.h>

// MPU6050
#define MPU_ADDR 0x68

// NRF24
#define CE_PIN 9
#define CSN_PIN 10

RF24 radio(CE_PIN, CSN_PIN);

const uint8_t address[][6] = { "1Node", "2Node" };
const uint8_t radionumber = 0;

// VARIABLES
float pitch = 0, roll = 0;
unsigned long prevTime = 0;

char command = 'S';
char feedback = 'N';

// ---------------- MPU FUNCTIONS ----------------

// Initialize MPU6050
void setupMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);  // Power management
  Wire.write(0);     // Wake up MPU6050
  Wire.endTransmission(true);
}

// Read raw MPU data
void readMPU(int16_t &ax, int16_t &ay, int16_t &az,
             int16_t &gx, int16_t &gy, int16_t &gz) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 14, true);

  ax = Wire.read() << 8 | Wire.read();
  ay = Wire.read() << 8 | Wire.read();
  az = Wire.read() << 8 | Wire.read();

  Wire.read(); Wire.read(); // skip temp

  gx = Wire.read() << 8 | Wire.read();
  gy = Wire.read() << 8 | Wire.read();
  gz = Wire.read() << 8 | Wire.read();
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(9600);
  Wire.begin();

  // MPU INIT
  setupMPU();
  Serial.println("MPU initialized (raw)");

  if (!radio.begin()) {
    Serial.println("NRF not detected!");
  } else {
    Serial.println("NRF working");
  }

  radio.printDetails();  // 🔥 VERY IMPORTANT DEBUG

  radio.setDataRate(RF24_250KBPS);   // more stable
  radio.setChannel(108);             // avoid WiFi interference
  radio.setRetries(3,5);             // retry logic

  radio.setPALevel(RF24_PA_LOW);

  radio.startListening();
  radio.openReadingPipe(1, address[!radionumber]);
  radio.openWritingPipe(address[radionumber]);

  prevTime = millis();
}

// ---------------- LOOP ----------------

void loop() {

  // READ MPU
  int16_t ax, ay, az, gx, gy, gz;
  readMPU(ax, ay, az, gx, gy, gz);

  // CONVERT
  float accX = ax / 16384.0;
  float accY = ay / 16384.0;
  float accZ = az / 16384.0;

  float gyroX = gx / 131.0;
  float gyroY = gy / 131.0;

  // TIME
  float dt = (millis() - prevTime) / 1000.0;
  prevTime = millis();

  // ANGLES
  float accPitch = atan(accX / sqrt(accY * accY + accZ * accZ)) * 180 / PI;
  float accRoll  = atan(accY / sqrt(accX * accX + accZ * accZ)) * 180 / PI;

  float gyroPitchRate = gyroY;
  float gyroRollRate  = gyroX;

  // COMPLEMENTARY FILTER
  pitch = 0.98 * (pitch + gyroPitchRate * dt) + 0.02 * accPitch;
  roll  = 0.98 * (roll  + gyroRollRate  * dt) + 0.02 * accRoll;

  // DEBUG MPU
  Serial.print("AccX: "); Serial.print(accX);
  Serial.print(" AccY: "); Serial.print(accY);
  Serial.print(" AccZ: "); Serial.print(accZ);

  Serial.print(" | GyroX: "); Serial.print(gyroX);
  Serial.print(" GyroY: "); Serial.print(gyroY);

  Serial.print(" | Pitch: "); Serial.print(pitch);
  Serial.print(" Roll: "); Serial.print(roll);

  // COMMAND LOGIC
  if (abs(pitch) > abs(roll)) {
    if (pitch > 15) command = 'F';
    else if (pitch < -15) command = 'B';
    else command = 'S';
  } else {
    if (roll > 15) command = 'R';
    else if (roll < -15) command = 'L';
    else command = 'S';
  }

  Serial.print(" | Command: "); Serial.print(command);

  // SEND COMMAND
  radio.stopListening();
  bool report = radio.write(&command, sizeof(command));

  // RECEIVE FEEDBACK
  radio.startListening();
  unsigned long start = millis();

  while (millis() - start < 50) {
    if (radio.available()) {
      radio.read(&feedback, sizeof(feedback));
      break;
    }
  }

  // DEBUG FEEDBACK
  Serial.print(" | Feedback: "); Serial.print(feedback);
  Serial.print(" | TX Status: ");
  Serial.println(report ? "OK" : "FAIL");

  Serial.println("--------------------------------");

  delay(50);
}