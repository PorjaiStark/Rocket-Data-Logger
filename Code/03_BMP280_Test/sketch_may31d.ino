#include <Wire.h>
#include <Adafruit_BMP280.h>

#define SDA_PIN 14
#define SCL_PIN 15

Adafruit_BMP280 bmp;

bool scanBMP280();
bool initBMP280();

bool scanBMP280()
{
  Serial.println("Scanning I2C Bus");
  bool found = false;
  for (uint8_t address = 1; address < 127; address++)
  {
    Wire.beginTransmission(address);

    if (Wire.endTransmission() == 0)
    {
      Serial.print("Found Device : 0x");

      if (address < 16)
        Serial.print("0");

      Serial.println(address, HEX);

      if (address == 0x76 || address == 0x77)
      {
        found = true;
      }
    }
  }

  if (!found)
  {
    Serial.println("BMP280 NOT FOUND,CHECK WIRING AND POWER SUPPLY");
    return false;
  }

  Serial.println("BMP280 FOUND");
  return true;
}

bool initBMP280()
{
  if (bmp.begin(0x76))
  {
    Serial.println("BMP280 INIT OK @ 0x76");
  }
  else if (bmp.begin(0x77))
  {
    Serial.println("BMP280 INIT OK @ 0x77");
  }
  else
  {
    Serial.println("BMP280 INIT FAIL");
    return false;
  }

  bmp.setSampling(
      Adafruit_BMP280::MODE_NORMAL,
      Adafruit_BMP280::SAMPLING_X2,
      Adafruit_BMP280::SAMPLING_X16,
      Adafruit_BMP280::FILTER_X16,
      Adafruit_BMP280::STANDBY_MS_1);
  return true;
}
void setup()
{
  Serial.begin(115200);

  unsigned long start = millis();
  while (!Serial && millis() - start < 3000);

  Serial.println();
  Serial.println("===== BMP280 TEST =====");

  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();

  if (!scanBMP280())
  {
    while (1)
    {
      delay(1000);
    }
  }

  if (!initBMP280())
  {
    while (1)
    {
      delay(1000);
    }
  }

  Serial.println("BMP280 READY");
  Serial.println();
}

void loop()
{
  Serial.print("Temperature = ");Serial.print(bmp.readTemperature());Serial.println(" C");
  Serial.print("Pressure    = ");Serial.print(bmp.readPressure());Serial.println(" Pa");
  Serial.print("Altitude    = ");Serial.print(bmp.readAltitude(1013.25));Serial.println(" m");
  Serial.println("xxxxxxxxxxxx");
  delay(1000);
}




