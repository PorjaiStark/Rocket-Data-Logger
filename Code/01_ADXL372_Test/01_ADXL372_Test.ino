#include <SPI.h>
#include "ADXL372.h"

#define PIN_MISO  4
#define PIN_CS    5
#define PIN_SCK   6
#define PIN_MOSI  7

#define REG_DEVID 0x00

ADXL372class ADXL372(PIN_CS);

float x, y, z;
uint8_t readRegister(uint8_t reg);

uint8_t readRegister(uint8_t reg)
{
  digitalWrite(PIN_CS, LOW);
  SPI.transfer(0x80 | reg);
  uint8_t value = SPI.transfer(0x00);
  digitalWrite(PIN_CS, HIGH);

  return value;
}

void setup()
{
  Serial.begin(115200);
  while(!Serial){
    delay(2000);
  }
  Serial.println("ADXL372 START");

  SPI.setRX(PIN_MISO);
  SPI.setTX(PIN_MOSI);
  SPI.setSCK(PIN_SCK);
  SPI.begin();
  Serial.println("BEGIN");

  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);

  
  uint8_t devid = readRegister(REG_DEVID);// Check Device ID

  Serial.print("DEVID = 0x");
  if (devid < 16) Serial.print("0");
  Serial.println(devid, HEX);
  if (devid != 0xAD)
  {
    Serial.println("FAIL : ADXL372 NOT FOUND,CHECK YOUR WIRING OR POWER SUPPLY");
    while (1)
    {
      delay(1000);
    }
  }
  Serial.println("PASS : ADXL372 DETECTED");

 
  ADXL372.begin();
  ADXL372.setOperatingMode(STANDBY);
  ADXL372.setOdr(ODR_6400Hz);
  ADXL372.setBandwidth(BW_3200Hz);
  ADXL372.setOperatingMode(MEASUREMENT);
  Serial.println("START");
}

void loop()
{
  ADXL372.readAcceleration(x, y, z);
  Serial.print("X: ");Serial.print(x);
  Serial.print("  Y: ");Serial.print(y);
  Serial.print("  Z: ");Serial.println(z);
  delay(100);
}

