#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <Adafruit_BME680.h>
#include <bme68x.h>
#include <bme68x_defs.h>

#define SEALEVELPRESSURE_HPA (1013.25)

// Display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

File output_file;
Adafruit_BME680 bme;

// Defining timer periods (milliseconds)
const int FIVE_SECONDS = 5000;
const int TEN_SECONDS  = 10000;

// Runs once on start.
void setup() {
  Serial.begin(9600);

  // Setting up SD card.
  if (!SD.begin(4)) {
    Serial.println("SD card initialization failed!");
    while (1);
  }

  // Open the file.
  output_file = SD.open("data.csv", FILE_WRITE);

  // Write the header line.
  output_file.println("brd_time,temp,hum,pressure,alt,gas_r");
  output_file.flush();

  // Starting the BME sensor
  if (!bme.begin()) {
    Serial.println("Could not find the BME sensor!");
    while (1);
  }

  // Sensor configuration
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
  bme.setGasHeater(320, 150);  // 320°C for 150 ms

  // Initialize the display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("BME680 Ready");
  display.display();
}

// Loops forever
void loop() {
  if (bme.performReading() && output_file) {
    // Write to SD card (still in Celsius for scientific consistency)
    output_file.print(millis());  output_file.print(",");
    output_file.print(bme.temperature);  output_file.print(",");
    output_file.print(bme.humidity); output_file.print(",");
    output_file.print(bme.pressure); output_file.print(",");
    output_file.print(bme.readAltitude(SEALEVELPRESSURE_HPA)); output_file.print(",");
    output_file.print(bme.gas_resistance);
    output_file.println();
    output_file.flush();

    // Convert temperature to Fahrenheit
    float tempF = (bme.temperature * 9.0 / 5.0) + 32.0;

    // Display on OLED
    display.clearDisplay();
    display.setCursor(0, 0);
    display.print("Temp: "); display.print(tempF); display.println(" F");
    display.print("Hum:  "); display.print(bme.humidity); display.println(" %");
    display.print("Pres: "); display.print(bme.pressure / 100.0); display.println(" hPa");
    display.print("Alt:  "); display.print(bme.readAltitude(SEALEVELPRESSURE_HPA)); display.println(" m");
    display.print("Gas:  "); display.print(bme.gas_resistance / 1000.0); display.println(" kOhm");
    display.display();

  } else {
    output_file.println("Could not read BME sensor. :(");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Sensor Error");
    display.display();
  }

  delay(TEN_SECONDS);
}