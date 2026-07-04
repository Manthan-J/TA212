#include <NewPing.h>

#include <RF24.h>
#include <SPI.h>


#define CE_PIN 3
#define CSN_PIN 10
#define TRIGGER_PIN  2
#define ECHO_PIN  A0
#define MAX_DISTANCE 200 

RF24 radio(CE_PIN, CSN_PIN);
NewPing sonar(TRIGGER_PIN, ECHO_PIN, MAX_DISTANCE);

const uint8_t address[][6] = { "1Node", "2Node" };
const uint8_t radionumber = 1;

char command = 'S';

void setup() {
  Serial.begin(115200);

  if (!radio.begin()) {
    Serial.println(F("radio hardware is not responding!!"));
    while (1) {}  // hold in infinite loop
  }

  radio.setPALevel(RF24_PA_LOW);  // RF24_PA_MAX is default.

  radio.startListening();
  radio.openReadingPipe(1, address[!radionumber]);  // using pipe 1
  radio.openWritingPipe(address[radionumber]);

  pinMode(4, OUTPUT);
  pinMode(5, OUTPUT);
  pinMode(6, OUTPUT);
  pinMode(7, OUTPUT);
  pinMode(8, OUTPUT);
  pinMode(9, OUTPUT);

}

void loop() {
  char feedback = 'N';

  // 📡 CHECK RADIO
  if(radio.available()){
    radio.read(&command, sizeof(command));

    // 🔍 DEBUG RECEIVED COMMAND
    Serial.print("Received Command: ");
    Serial.println(command);
  } else {
    Serial.println("No radio data");
  }

  // 📏 ULTRASONIC DEBUG
  int dist = sonar.ping_cm();
  Serial.print("Distance: ");
  Serial.print(dist);
  Serial.println(" cm");

  if(dist < 25 && dist != 0){
    feedback = 'D';
    Serial.println("Obstacle detected → STOP");
    stopmotors();
  } else{
    if(command == 'F'){
      Serial.println("Moving Forward");
      forward();
    }else if(command == 'B'){
      Serial.println("Moving Backward");
      backward();
    }else if(command == 'R'){
      Serial.println("Turning Right");
      right();
    }else if(command == 'L'){
      Serial.println("Turning Left");
      left();
    }else{
      Serial.println("Stopping");
      stopmotors();
    }
  }

  // 📤 SEND FEEDBACK
  radio.stopListening();
  bool report = radio.write(&feedback, sizeof(feedback));
  radio.startListening();

  // 🔍 DEBUG FEEDBACK STATUS
  Serial.print("Feedback Sent: ");
  Serial.print(feedback);
  Serial.print(" | Status: ");
  Serial.println(report ? "Success" : "Failed");

  Serial.println("----------------------");

  delay(100);
}

// --- MOVEMENT LOGIC ---

void forward() {
 
  // Motor 1 forward
  digitalWrite(4, HIGH);
  digitalWrite(7, LOW);
  analogWrite(5, 150);

  // Motor 2 forward
  digitalWrite(8, HIGH);
  digitalWrite(9, LOW);
  analogWrite(6, 150);
}

void backward() {

  digitalWrite(4, LOW);
  digitalWrite(7, HIGH);
  analogWrite(5, 150);

  digitalWrite(8, LOW);
  digitalWrite(9, HIGH);
  analogWrite(6, 150);
}

void right() {

  digitalWrite(4, LOW);
  digitalWrite(7, LOW);
  analogWrite(5, 150);

  digitalWrite(8, HIGH);
  digitalWrite(9, LOW);
  analogWrite(6, 150);
}

void left() {

  digitalWrite(4, HIGH);
  digitalWrite(7, LOW);
  analogWrite(5, 150);

  digitalWrite(8, LOW);
  digitalWrite(9, LOW);
  analogWrite(6, 150);
}


void stopmotors() {

  digitalWrite(4, LOW);
  digitalWrite(7, LOW);
  analogWrite(5, 0);

  digitalWrite(8, LOW);
  digitalWrite(9, LOW);
  analogWrite(6, 0);
}