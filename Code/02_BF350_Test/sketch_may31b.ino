#define BF350_1 26   // ADC0
#define BF350_2 27   // ADC1
#define BF350_3 28   // ADC2

uint32_t count = 0;
uint32_t t0;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  while(!Serial){
    delay(2000);
  }
  Serial.println("BF350 TEST");
  t0 = micros();
}

void loop() {

  uint16_t adc1 = analogRead(BF350_1);
  uint16_t adc2 = analogRead(BF350_2);
  uint16_t adc3 = analogRead(BF350_3);
  count++;

  if (count % 100 == 0) {
    Serial.print("ADC1=");
    Serial.print(adc1);

    Serial.print(" ADC2=");
    Serial.print(adc2);

    Serial.print(" ADC3=");
    Serial.println(adc3);
  }

  if (count == 6400) {
    uint32_t dt = micros() - t0;

    Serial.println("xxxxxxxxxxx");
    Serial.print("Samples = ");Serial.println(count);
    Serial.print("Time(us) = ");Serial.println(dt);
    Serial.print("Rate(Hz) = ");Serial.println(6400.0 / (dt / 1000000.0));
    Serial.println("xxxxxxxxxxx");
    count = 0;
    t0 = micros();
  }
}
