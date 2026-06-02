#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include "hardware/timer.h"
#include "hardware/sync.h"
#include "ADXL372.h"
#include <Adafruit_BMP280.h>
 
// ADXL372
#define ADXL_MISO  4
#define ADXL_CS    5
#define ADXL_SCK   6
#define ADXL_MOSI  7
 
// SD
#define SD_MISO   12
#define SD_CS     13
#define SD_SCK    14
#define SD_MOSI   15
 
// BMP280
#define BMP_SDA   20
#define BMP_SCL   21
 
// BF350
#define STRAIN1_PIN 26
#define STRAIN2_PIN 27
#define STRAIN3_PIN 28
 
// CONFIG
#define BUFFER_SIZE      3200    // samples per buffer half ~0.5 s at 6400 Hz
#define ACCEL_RANGE_G    200.0f  // ADXL372 fixed range +-200 g
#define BMP_INTERVAL_MS  10      // BMP280 100 Hz
#define FAST_FILENAME    "fast.bin"
#define SLOW_FILENAME    "slow.bin"
 
// DATA STRUCTURES
struct __attribute__((packed)) FastSample {
    uint32_t t_us;
    int16_t  ax, ay, az;   
    uint16_t s1, s2, s3;   
};
static_assert(sizeof(FastSample) == 18, "FastSample must be 18 bytes");
 
struct __attribute__((packed)) SlowSample {
    uint32_t t_us;
    float    pressure_pa;
    float    temp_c;
};
static_assert(sizeof(SlowSample) == 12, "SlowSample must be 12 bytes");
 
// DOUBLE BUFFER
FastSample bufferA[BUFFER_SIZE];
FastSample bufferB[BUFFER_SIZE];
 
volatile FastSample* writeBuffer = bufferA;
volatile FastSample* readBuffer  = bufferB;
volatile uint32_t    writeIndex  = 0;
volatile bool        bufferReady = false;
 
spin_lock_t* bufSwapLock;
 
ADXL372class ADXL372(ADXL_CS);
Adafruit_BMP280 bmp;
 
// DIAG
volatile uint32_t sampleCount   = 0;
volatile uint32_t overflowCount = 0;
volatile uint32_t maxISR_us     = 0;
 
repeating_timer_t sampleTimer;
 
// ISR Core 0 6400 Hz
bool sampleISR(repeating_timer_t* rt)
{
    uint32_t t0 = micros();
 
    if (bufferReady) {
        overflowCount++;
        return true;
    }
 
    float ax, ay, az;
    ADXL372.readAcceleration(ax, ay, az);
 
    FastSample& s = writeBuffer[writeIndex];
    s.t_us = t0;
    s.ax   = (int16_t)(ax * (32767.0f / ACCEL_RANGE_G));
    s.ay   = (int16_t)(ay * (32767.0f / ACCEL_RANGE_G));
    s.az   = (int16_t)(az * (32767.0f / ACCEL_RANGE_G));
    s.s1   = (uint16_t)analogRead(STRAIN1_PIN);
    s.s2   = (uint16_t)analogRead(STRAIN2_PIN);
    s.s3   = (uint16_t)analogRead(STRAIN3_PIN);
 
    writeIndex++;
    sampleCount++;
 
    if (writeIndex >= BUFFER_SIZE) {
        writeIndex = 0;
 
        uint32_t save = spin_lock_blocking(bufSwapLock);
        volatile FastSample* tmp = writeBuffer;
        writeBuffer = readBuffer;
        readBuffer  = tmp;
        bufferReady = true;
        spin_unlock(bufSwapLock, save);
    }
 
    uint32_t dt = micros() - t0;
    if (dt > maxISR_us) maxISR_us = dt;
 
    return true;
}
 
void setup()
{
    Serial.begin(115200);
    { unsigned long t = millis(); while (!Serial && millis() - t < 3000); }
    Serial.println("=== DATALOGGER BOOT ===");
 
    int lockId = spin_lock_claim_unused(true);
    bufSwapLock = spin_lock_instance(lockId);
 
    SPI.setRX(ADXL_MISO);
    SPI.setTX(ADXL_MOSI);
    SPI.setSCK(ADXL_SCK);
    SPI.begin();
 
    ADXL372.begin();
    ADXL372.setOperatingMode(STANDBY);
    ADXL372.setOdr(ODR_6400Hz);
    ADXL372.setBandwidth(BW_3200Hz);
    ADXL372.setOperatingMode(MEASUREMENT);
    Serial.println("CORE0 ADXL372 READY");
 
    analogReadResolution(12);
    Serial.println("CORE0 ADC READY");
 
    // ISR @ 6400 Hz  
    add_repeating_timer_us(-156, sampleISR, NULL, &sampleTimer);
    Serial.println("CORE0 Sampling START @ 6400 Hz");
}
 
void loop()
{
    static uint32_t lastCheck  = 0;
    static uint32_t lastSample = 0;
 
    uint32_t now = millis();
    if (now - lastCheck < 1000) return;
    lastCheck = now;
 
    uint32_t rate = sampleCount - lastSample;
    lastSample = sampleCount;
 
    Serial.println("── SYSTEM CHECK ──");
    Serial.print("  Sample rate  : "); Serial.print(rate);      Serial.println(" Hz");
    Serial.print("  Overflows    : "); Serial.println(overflowCount);
    Serial.print("  Max ISR time : "); Serial.print(maxISR_us); Serial.println(" µs");
    Serial.print("  Rate     "); Serial.println((rate >= 6300 && rate <= 6500) ? "PASS" : "ERROR");
    Serial.print("  Overflow "); Serial.println(overflowCount == 0             ? "PASS" : "DETECTED");
    Serial.print("  ISR      "); Serial.println(maxISR_us < 150                ? "PASS" : "TOO SLOW");
    Serial.println("──────────────────");
 
    maxISR_us = 0;
}
 
File fastFile;
File slowFile;
uint32_t fastBytesWritten = 0;
uint32_t slowBytesWritten = 0;
uint32_t lastBmpTime      = 0;
 
void setup1()
{
    SPI1.setRX(SD_MISO);
    SPI1.setTX(SD_MOSI);
    SPI1.setSCK(SD_SCK);
 
    if (!SD.begin(SD_CS, SPI1)) {
        Serial.println("CORE1 SD INIT FAILED");
        while (true) tight_loop_contents();
    }
    Serial.println("CORE1 SD READY");
 
    fastFile = SD.open(FAST_FILENAME, FILE_WRITE);
    slowFile = SD.open(SLOW_FILENAME, FILE_WRITE);
 
    if (!fastFile || !slowFile) {
        Serial.println("CORE1 Cannot open output files");
        while (true) tight_loop_contents();
    }
 
    Wire.setSDA(BMP_SDA);
    Wire.setSCL(BMP_SCL);
    Wire.begin();
 
    if (!bmp.begin(0x76)) {
        Serial.println("CORE1 BMP280 not found");
    } else {
        bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                        Adafruit_BMP280::SAMPLING_X2,
                        Adafruit_BMP280::SAMPLING_X16,
                        Adafruit_BMP280::FILTER_X16,
                        Adafruit_BMP280::STANDBY_MS_1);
        Serial.println("CORE1 BMP280 READY");
    }
 
    lastBmpTime = millis();
}
 
void loop1()
{
    // Fast buffer flush 
    bool ready;
    {
        uint32_t save = spin_lock_blocking(bufSwapLock);
        ready = bufferReady;
        spin_unlock(bufSwapLock, save);
    }
 
    if (ready) {
        size_t bytes = fastFile.write(
            (const uint8_t*)readBuffer,
            BUFFER_SIZE * sizeof(FastSample)
        );
        fastFile.flush();
        fastBytesWritten += bytes;
 
        uint32_t save = spin_lock_blocking(bufSwapLock);
        bufferReady = false;
        spin_unlock(bufSwapLock, save);
    }
 
    // Slow buffer flush BMP280 @ 100 Hz 
    uint32_t now = millis();
    if (now - lastBmpTime >= BMP_INTERVAL_MS) {
        lastBmpTime = now;
 
        SlowSample ss;
        ss.t_us        = micros();
        ss.pressure_pa = bmp.readPressure();
        ss.temp_c      = bmp.readTemperature();
 
        size_t bytes = slowFile.write((const uint8_t*)&ss, sizeof(SlowSample));
        slowBytesWritten += bytes;
 
        static uint32_t slowFlushCount = 0;
        if (++slowFlushCount >= 100) {   // flush every 1 s
            slowFile.flush();
            slowFlushCount = 0;
        }
    }
 
    // Stats every 5 s
    static uint32_t lastStats = 0;
    if (now - lastStats >= 5000) {
        lastStats = now;
        Serial.print("[CORE1] fast.bin ");
        Serial.print(fastBytesWritten / 1024);
        Serial.print(" KB | slow.bin ");
        Serial.print(slowBytesWritten);
        Serial.println(" bytes");
    }
}
 

