Dual-core data logging system for rocket payload using Raspberry Pi Pico (RP2040).
Records high-speed accelerometer, strain gauge, and environmental data to SD card.

System Architecture
Core 0 (ISR @ 6400 Hz)
  ├── Read ADXL372 (SPI0)
  ├── Read strain gauges × 3 (ADC)
  ├── Timestamp (micros)
  └── Push to double buffer

Core 1 (loop1)
  ├── Flush buffer -> fast.bin 
  └── Read BMP280 @ 100 Hz -> slow.bin 


Libraries
arduino-pico — RP2040 Arduino core 
Adafruit BMP280
ADXL372 (custom)
SD (built-in Arduino)

