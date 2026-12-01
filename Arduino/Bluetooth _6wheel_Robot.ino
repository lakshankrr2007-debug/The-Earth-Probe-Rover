#include <SoftwareSerial.h>
#include <DHT.h>

// ====================================================
// BLUETOOTH
// HC-05 TX -> Arduino pin 10
// HC-05 RX -> Arduino pin 11 (through a divider if 5V Arduino)
// ====================================================
SoftwareSerial bluetooth(10, 11);   // RX, TX

// ====================================================
// MOTOR DRIVER PINS
// LEFT  SIDE = 3 motors on one channel
// RIGHT SIDE = 3 motors on one channel
// ====================================================
const int LEFT_IN1 = 2;
const int LEFT_IN2 = 3;
const int LEFT_EN  = 5;    // PWM

const int RIGHT_IN1 = 4;
const int RIGHT_IN2 = 7;
const int RIGHT_EN  = 6;   // PWM

int motorSpeed = 200;

// ====================================================
// SENSORS
// ====================================================
#define DHT_PIN   8
#define DHT_TYPE  DHT11        // change to DHT22 if you use a DHT22
#define SOIL_PIN  A0

// Soil sensor calibration (adjust for your module):
//   SOIL_DRY = raw ADC value in dry air
//   SOIL_WET = raw ADC value when submerged in water
// Many modules read HIGH when dry, LOW when wet.
// If your reading is inverted, swap these two values.
const int SOIL_DRY = 1023;
const int SOIL_WET = 300;

DHT dht(DHT_PIN, DHT_TYPE);

// How often to send JSON to the Raspberry Pi (ms)
const unsigned long SENSOR_INTERVAL_MS = 2000;
unsigned long lastSensorSend = 0;

// ====================================================
// SETUP
// ====================================================
void setup()
{
  Serial.begin(9600);
  bluetooth.begin(9600);

  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(LEFT_EN, OUTPUT);

  pinMode(RIGHT_IN1, OUTPUT);
  pinMode(RIGHT_IN2, OUTPUT);
  pinMode(RIGHT_EN, OUTPUT);

  stopRobot();

  dht.begin();

  Serial.println("Bluetooth 6-Wheel Robot Ready");
}

// ====================================================
// MAIN LOOP
// ====================================================
void loop()
{
  // ----- Bluetooth command handling -----
  if (bluetooth.available())
  {
    char command = bluetooth.read();

    switch (command)
    {
      case 'F':
      case 'f': moveForward();  break;

      case 'B':
      case 'b': moveBackward(); break;

      case 'L':
      case 'l': turnLeft();     break;

      case 'R':
      case 'r': turnRight();    break;

      case 'S':
      case 's': stopRobot();    break;

      default:
        break;
    }
  }

  // ----- Periodic JSON sensor output to Raspberry Pi -----
  if (millis() - lastSensorSend >= SENSOR_INTERVAL_MS)
  {
    lastSensorSend = millis();
    sendSensorJson();
  }
}

// ====================================================
// SENSOR JSON OUTPUT
// Format:
//   {"temp":28.5,"hum":65.0,"soil":47}
// If DHT read fails, "null" is sent instead of NaN
// so the JSON stays valid and app.py can parse it.
// ====================================================
void sendSensorJson()
{
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  int soilRaw = analogRead(SOIL_PIN);
  int soilPct = map(soilRaw, SOIL_DRY, SOIL_WET, 0, 100);
  soilPct = constrain(soilPct, 0, 100);

  Serial.print('{');

  Serial.print("\"temp\":");
  if (isnan(t)) Serial.print("null");
  else          Serial.print(t, 1);

  Serial.print(",\"hum\":");
  if (isnan(h)) Serial.print("null");
  else          Serial.print(h, 1);

  Serial.print(",\"soil\":");
  Serial.print(soilPct);

  Serial.println('}');
}

// ====================================================
// FORWARD
// ====================================================
void moveForward()
{
  digitalWrite(LEFT_IN1, HIGH);
  digitalWrite(LEFT_IN2, LOW);

  digitalWrite(RIGHT_IN1, HIGH);
  digitalWrite(RIGHT_IN2, LOW);

  analogWrite(LEFT_EN, motorSpeed);
  analogWrite(RIGHT_EN, motorSpeed);
}

// ====================================================
// BACKWARD
// ====================================================
void moveBackward()
{
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, HIGH);

  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, HIGH);

  analogWrite(LEFT_EN, motorSpeed);
  analogWrite(RIGHT_EN, motorSpeed);
}

// ====================================================
// LEFT TURN (pivot)
// Left motors backward, right motors forward
// ====================================================
void turnLeft()
{
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, HIGH);

  digitalWrite(RIGHT_IN1, HIGH);
  digitalWrite(RIGHT_IN2, LOW);

  analogWrite(LEFT_EN, motorSpeed);
  analogWrite(RIGHT_EN, motorSpeed);
}

// ====================================================
// RIGHT TURN (pivot)
// Left motors forward, right motors backward
// ====================================================
void turnRight()
{
  digitalWrite(LEFT_IN1, HIGH);
  digitalWrite(LEFT_IN2, LOW);

  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, HIGH);

  analogWrite(LEFT_EN, motorSpeed);
  analogWrite(RIGHT_EN, motorSpeed);
}

// ====================================================
// STOP
// ====================================================
void stopRobot()
{
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, LOW);

  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, LOW);

  analogWrite(LEFT_EN, 0);
  analogWrite(RIGHT_EN, 0);
}
