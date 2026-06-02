#include <SPI.h>
#include "ADXL372.h"
#include "hardware/timer.h"

//ADXL372
#define PIN_MISO 4
#define PIN_CS   5
#define PIN_SCK  6
#define PIN_MOSI 7

ADXL372class ADXL372(PIN_CS);

// BF350
#define STRAIN1_PIN 26
#define STRAIN2_PIN 27
#define STRAIN3_PIN 28

// BUFFER
#define BUFFER_SIZE 3200

struct FastSample
{
  uint32_t t;

  float ax;
  float ay;
  float az;

  uint16_t s1;
  uint16_t s2;
  uint16_t s3;
};

FastSample buffer[BUFFER_SIZE];

volatile uint32_t writeIndex = 0;
volatile uint32_t sampleCount = 0;
volatile bool bufferFull = false;

repeating_timer_t sampleTimer;

// ISR @ 6400 Hz
bool sampleISR(repeating_timer_t *t)
{
  if (bufferFull)
  {
    return false; 
  }

  float ax, ay, az;

  ADXL372.readAcceleration(ax, ay, az);

  buffer[writeIndex].t = micros();

  buffer[writeIndex].ax = ax;
  buffer[writeIndex].ay = ay;
  buffer[writeIndex].az = az;

  buffer[writeIndex].s1 = analogRead(STRAIN1_PIN);
  buffer[writeIndex].s2 = analogRead(STRAIN2_PIN);
  buffer[writeIndex].s3 = analogRead(STRAIN3_PIN);

  writeIndex++;
  sampleCount++;

  if (writeIndex >= BUFFER_SIZE)
  {
    bufferFull = true;
    return false;
  }

  return true;
}

// Setup
void setup()
{
  Serial.begin(115200);

  unsigned long start = millis();
  while (!Serial && millis() - start < 3000);

  Serial.println();
  Serial.println("TEST");

  // SPI
  SPI.setRX(PIN_MISO);
  SPI.setTX(PIN_MOSI);
  SPI.setSCK(PIN_SCK);
  SPI.begin();

  // ADXL372
  ADXL372.begin();
  ADXL372.setStatusCheck(true);
  ADXL372.setOperatingMode(STANDBY);
  ADXL372.setOdr(ODR_6400Hz);
  ADXL372.setBandwidth(BW_3200Hz);
  ADXL372.setOperatingMode(MEASUREMENT);
  Serial.println("ADXL372 READY");

  // ADC
  analogReadResolution(12);
  Serial.println("ADC READY");

  // 6400 Hz
  add_repeating_timer_us(-156, sampleISR, NULL, &sampleTimer);
  Serial.println("SAMPLING START");
}

void loop()
{
  static uint32_t lastCount = 0;
  static uint32_t lastTime = millis();

  if (millis() - lastTime >= 1000)
  {
    uint32_t rate = sampleCount - lastCount;
    Serial.print("Rate = ");
    Serial.print(rate);
    Serial.println(" Hz");
    Serial.print("Index = ");
    Serial.println(writeIndex);
    Serial.println("xxxxxxxxxx");

    lastCount = sampleCount;
    lastTime = millis();
  }

  if (bufferFull)
  {
    Serial.println();
    Serial.println("BUFFER FULL");
    Serial.print("Samples = ");
    Serial.println(writeIndex);

    Serial.println();

    Serial.println("FIRST SAMPLE");
    Serial.print("t  = ");Serial.println(buffer[0].t);
    Serial.print("ax = ");Serial.println(buffer[0].ax);
    Serial.print("ay = ");Serial.println(buffer[0].ay);
    Serial.print("az = ");Serial.println(buffer[0].az);
    Serial.print("s1 = ");Serial.println(buffer[0].s1);
    Serial.println();
    Serial.println("LAST SAMPLE");

    Serial.print("t  = ");Serial.println(buffer[BUFFER_SIZE - 1].t);
    Serial.print("ax = ");Serial.println(buffer[BUFFER_SIZE - 1].ax);
    Serial.print("ay = ");Serial.println(buffer[BUFFER_SIZE - 1].ay);
    Serial.print("az = ");Serial.println(buffer[BUFFER_SIZE - 1].az);

    Serial.print("s1 = ");Serial.println(buffer[BUFFER_SIZE - 1].s1);

    while (1)
    {
      delay(1000);
    }
  }
}
