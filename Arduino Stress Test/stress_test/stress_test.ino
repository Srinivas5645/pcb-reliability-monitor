#include <Wire.h>
#include <Adafruit_INA219.h>
#include <Adafruit_MLX90614.h>
#include <Adafruit_SHT31.h>
#include <math.h>

// --- INA219 Setup ---
Adafruit_INA219 ina219;

// --- MLX90614 Setup ---
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

// --- SHT31-D Setup ---
Adafruit_SHT31 sht31 = Adafruit_SHT31();

// --- High Current Draw Pins ---
const int HIGH_CURRENT_PINS[] = {2, 3, 4, 5, 6, 7, 8, 9, 11, A0, A1, A2, A3, A6, A7};
const int NUM_HIGH_CURRENT_PINS = sizeof(HIGH_CURRENT_PINS) / sizeof(HIGH_CURRENT_PINS[0]);

// --- Timing Constants ---
const unsigned long TOTAL_DURATION_MS = 8UL * 60 * 60 * 1000; // 8 hours
const unsigned long INTERVAL_DURATION_MS = 1UL * 60 * 1000;   // 1 minute

// --- Timing Variables ---
unsigned long startTime;
unsigned long lastIntervalTime;
bool testCompleted = false;

// --- Benchmark Variables ---
unsigned long minComputeTime;
unsigned long maxComputeTime;
unsigned long totalComputeTime;
unsigned long computeCycles;
unsigned long lastCycleTime;

// --- New variable to track workload executions per minute ---
unsigned long loopExecutionsPerInterval = 0;

void resetBenchmarkStats() {
  minComputeTime = 4294967295UL; // max unsigned long
  maxComputeTime = 0;
  totalComputeTime = 0;
  computeCycles = 0;
}

void printSensorData() {
  float busvoltage = ina219.getBusVoltage_V();
  float shuntvoltage = ina219.getShuntVoltage_mV();
  float current_mA = ina219.getCurrent_mA();
  float power_mW = ina219.getPower_mW();
  float loadvoltage = busvoltage + (shuntvoltage / 1000.0F);

  float mlxObjectTempC = mlx.readObjectTempC();
  float mlxAmbientTempC = mlx.readAmbientTempC();

  float shtHumidity = sht31.readHumidity();

  Serial.println("--- Sensor Readings ---");
  Serial.print("Bus Voltage:   "); Serial.print(busvoltage); Serial.println(" V");
  Serial.print("Shunt Voltage: "); Serial.print(shuntvoltage); Serial.println(" mV");
  Serial.print("Load Voltage:  "); Serial.print(loadvoltage); Serial.println(" V");
  Serial.print("Current:       "); Serial.print(current_mA); Serial.println(" mA");
  Serial.print("Power:         "); Serial.print(power_mW); Serial.println(" mW");
  Serial.print("MLX Object Temp: "); Serial.print(mlxObjectTempC); Serial.println(" C");
  Serial.print("MLX Ambient Temp: "); Serial.print(mlxAmbientTempC); Serial.println(" C");
  Serial.print("SHT31 Humidity: "); Serial.print(shtHumidity); Serial.println(" %");
  Serial.println("-----------------------");
}

void printBenchmarkData() {
  Serial.println("--- Performance Benchmark ---");
  Serial.print("Last Cycle Time: "); Serial.print(lastCycleTime / 1000000.0, 6); Serial.println(" s");
  Serial.print("Min Cycle Time:  "); Serial.print(minComputeTime / 1000000.0, 6); Serial.println(" s");
  Serial.print("Max Cycle Time:  "); Serial.print(maxComputeTime / 1000000.0, 6); Serial.println(" s");
  Serial.print("Avg Cycle Time:  ");
  if (computeCycles > 0)
    Serial.print((totalComputeTime / (float)computeCycles) / 1000000.0, 6);
  else
    Serial.print("0");
  Serial.println(" s");
  Serial.println("-----------------------------");
}

void setup() {
  Serial.begin(9600);
  while (!Serial);

  Serial.println("--- Arduino Nano Endurance Test with ALL Sensors ---");

  randomSeed(analogRead(A0));

  Serial.println("Initializing INA219...");
  if (!ina219.begin()) {
    Serial.println("Failed to find INA219 chip! Check wiring.");
    while (1) delay(10);
  }
  Serial.println("INA219 initialized successfully.");

  Serial.println("Initializing MLX90614...");
  if (!mlx.begin()) {
    Serial.println("Error connecting to MLX90614. Check wiring.");
    while (1);
  }
  Serial.println("MLX90614 initialized successfully.");

  Serial.println("Initializing SHT31-D...");
  if (!sht31.begin()) {
    Serial.println("Error connecting to SHT31-D. Check wiring.");
    while (1);
  }
  Serial.println("SHT31-D initialized successfully.");

  for (int i = 0; i < NUM_HIGH_CURRENT_PINS; i++) {
    pinMode(HIGH_CURRENT_PINS[i], OUTPUT);
    digitalWrite(HIGH_CURRENT_PINS[i], HIGH);
  }
  Serial.print("Activating "); Serial.print(NUM_HIGH_CURRENT_PINS); Serial.println(" pins for current draw.");

  startTime = millis();
  lastIntervalTime = startTime;
  resetBenchmarkStats();

  Serial.println("Test started. Monitoring power, temp, humidity, and performance every 1 minute.");
}

void loop() {
  if (testCompleted) {
    Serial.println("Test completed. Arduino is idle.");
    delay(5000);
    return;
  }

  unsigned long currentTime = millis();
  unsigned long elapsedTime = currentTime - startTime;

  if (elapsedTime >= TOTAL_DURATION_MS) {
    Serial.println("\n**************************************");
    Serial.println("8-HOUR ENDURANCE TEST COMPLETED!");
    Serial.println("**************************************");
    printSensorData();
    printBenchmarkData();
    Serial.print("Loop Executions in last minute: ");
    Serial.println(loopExecutionsPerInterval);
    testCompleted = true;
    return;
  }

  // --- Read current and temperature ---
  float current_mA = ina219.getCurrent_mA();
  float temp = mlx.readObjectTempC();

  // --- Base workload ---
  int baseLoopCount = 5000;

  // Adjust workload for low current
  if (current_mA < 190.0) {
    float scaleFactor = 1.0 + (190.0 - current_mA) / 20.0;
    if (scaleFactor > 2.0) scaleFactor = 2.0;
    baseLoopCount = int(baseLoopCount * scaleFactor);
  }

  // Adjust workload for high temperature
  if (temp > 35.0) {
    float tempScale = 1.0 + (temp - 35.0) / 5.0;
    if (tempScale > 2.0) tempScale = 2.0;
    baseLoopCount = int(baseLoopCount * tempScale);
  }

  // Cap workload
  if (baseLoopCount > 20000) baseLoopCount = 20000;

  // --- Perform workload ---
  unsigned long computeStart = micros();
  volatile float complexResult = 1.0F;
  for (long i = 0; i < baseLoopCount; i++) {
    complexResult = sqrtf(complexResult + sinf((float)i * 0.001F) *
                          cosf((float)i * 0.002F) +
                          tanf((float)i * 0.003F));
    if (complexResult > 1000000.0F) complexResult = 1.0F;
  }
  unsigned long computeEnd = micros();

  // --- Track timing ---
  lastCycleTime = computeEnd - computeStart;
  if (lastCycleTime < minComputeTime) minComputeTime = lastCycleTime;
  if (lastCycleTime > maxComputeTime) maxComputeTime = lastCycleTime;
  totalComputeTime += lastCycleTime;
  computeCycles++;

  // Count how many workloads completed this minute
  loopExecutionsPerInterval++;

  // --- Print every 1 minute ---
  if (currentTime - lastIntervalTime >= INTERVAL_DURATION_MS) {
    unsigned long elapsedSeconds = elapsedTime / 1000;
    int currentHour = elapsedSeconds / 3600;
    int currentMinute = (elapsedSeconds % 3600) / 60;

    Serial.print("\n--- Interval Report: ");
    Serial.print(currentHour); Serial.print("h ");
    Serial.print(currentMinute); Serial.println("m ---");

    printSensorData();
    printBenchmarkData();
    Serial.print("Loop Executions in last minute: ");
    Serial.println(loopExecutionsPerInterval);

    // Reset stats
    resetBenchmarkStats();
    loopExecutionsPerInterval = 0;
    lastIntervalTime += INTERVAL_DURATION_MS;
  }
}
