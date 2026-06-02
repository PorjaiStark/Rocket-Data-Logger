#include <Arduino.h>

// BF350
#define STRAIN1_PIN 26
#define STRAIN2_PIN 27
#define STRAIN3_PIN 28

void setup()
{
    Serial.begin(115200);
    unsigned long t = millis();
    while (!Serial && millis() - t < 3000);

    analogReadResolution(12);
}

void loop()
{
    Serial.print(micros()); Serial.print(",");
    Serial.print(analogRead(STRAIN1_PIN)); Serial.print(",");
    Serial.print(analogRead(STRAIN2_PIN)); Serial.print(",");
    Serial.println(analogRead(STRAIN3_PIN));
}
