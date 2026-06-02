#include <SPI.h>
#include "ADXL372.h"
#include "hardware/timer.h"

// ADXL372
#define PIN_MISO 4
#define PIN_CS   5
#define PIN_SCK  6
#define PIN_MOSI 7

ADXL372class ADXL372(PIN_CS);

// BF350
#define STRAIN1_PIN 26
#define STRAIN2_PIN 27
#define STRAIN3_PIN 28

// Structure
struct FastSample
{
  uint32_t timestamp;

  float ax;
  float ay;
  float az;

  uint16_t s1;
  uint16_t s2;
  uint16_t s3;
};

volatile FastSample sample;
volatile uint32_t sampleCount = 0;
repeating_timer_t sampleTimer;

// 6400 Hz ISR
bool sampleISR(repeating_timer_t *t)
{
  sample.timestamp = micros();

  // ADXL372
  ADXL372.readAcceleration(
      sample.ax,
      sample.ay,
      sample.az);

  // BF350
  sample.s1 = analogRead(STRAIN1_PIN);
  sample.s2 = analogRead(STRAIN2_PIN);
  sample.s3 = analogRead(STRAIN3_PIN);

  sampleCount++;

  return true;
}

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
  Serial.println("ADXL372 PASS");

  // ADC
  analogReadResolution(12);
  Serial.println("ADC PASS");

  // timer
  add_repeating_timer_us(-156,sampleISR,NULL,&sampleTimer); //156 approx 6400 Hz
  Serial.println("6400Hz TIMER ");
  Serial.println();
}

void loop()
{
  static uint32_t lastCount = 0;
  static uint32_t lastTime = millis();

  if (millis() - lastTime >= 1000)
  {
    uint32_t rate = sampleCount - lastCount;

    Serial.print("Rate = ");Serial.print(rate);
    Serial.println(" Hz");

    Serial.print("AX = ");Serial.print(sample.ax);
    Serial.print(" AY = ");Serial.print(sample.ay);
    Serial.print(" AZ = ");Serial.println(sample.az);

    Serial.print("S1 = ");Serial.print(sample.s1);
    Serial.print(" S2 = ");Serial.print(sample.s2);
    Serial.print(" S3 = ");Serial.println(sample.s3);

    Serial.println("xxxxxxxxxx");

    lastCount = sampleCount;
    lastTime = millis();
  }
}
