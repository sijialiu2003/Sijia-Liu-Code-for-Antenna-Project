#include <Wire.h>         
#include <Adafruit_SHT31.h>
#include <SoftwareSerial.h>

#define SHT35_I2C_ADDRESS 0x44 

#define DISPLAY_RX_PIN 2 
#define DISPLAY_TX_PIN 3

#define SERIAL_BAUD_RATE 115200

const unsigned long SHT35_READ_INTERVAL_MS = 1000;

const float TEMP_THRESHOLD_HIGH = 40.0;
const float TEMP_THRESHOLD_LOW = 20.0; 

const float TEMP_LOW_RANGE_HIGH = 8.0;
const float TEMP_LOW_RANGE_LOW = 5.0;
const float HUMIDITY_LOW_RANGE_HIGH = 20.0;
const float HUMIDITY_LOW_RANGE_LOW = 10.0;

Adafruit_SHT31 sht35;
SoftwareSerial displaySerial(DISPLAY_RX_PIN, DISPLAY_TX_PIN);

float currentTemperature = 0.0;
float currentHumidity = 0.0;

unsigned long lastSHT35ReadTime = 0;

int currentPageOnDisplay = -1;

bool page0SentForLowTemp = false;

void initSHT35();
void sendPageCommand(int pageNum);
void updateDisplayBasedOnTemperature();

void setup() {
    Serial.begin(115200);
    Serial.println("--- STARTING ---");

    displaySerial.begin(SERIAL_BAUD_RATE);
    Serial.print("The soft serial port has been initialized, the baud rate: ");
    Serial.println(SERIAL_BAUD_RATE);

    delay(500);
    Serial.println("WAIT FOR THE SCREEN TO START...");

    Wire.begin(); 

    initSHT35();

    currentTemperature = sht35.readTemperature();
    currentHumidity = sht35.readHumidity();
    if (!isnan(currentTemperature)) {
        Serial.print("INITIAL TEMPERATURE: "); Serial.print(currentTemperature); Serial.println(" C");
        Serial.print("INITIAL HUMIDITY: "); Serial.print(currentHumidity); Serial.println(" %");
        updateDisplayBasedOnTemperature();
    } else {
        Serial.println("FAILED TO READ INITIAL SHT35 data!");
        sendPageCommand(0);
        currentPageOnDisplay = 0;
    }
}


void loop() {
    unsigned long currentTime = millis();

    if (currentTime - lastSHT35ReadTime >= SHT35_READ_INTERVAL_MS) {
        Serial.println(">>> Initiating SHT35 measurement...");

        currentTemperature = sht35.readTemperature();
        currentHumidity = sht35.readHumidity();

        if (!isnan(currentTemperature)) {
            Serial.print("CURRENT TEMPERATURE: "); Serial.print(currentTemperature); Serial.println(" C");
            Serial.print("CURRENT HUMIDITY: "); Serial.print(currentHumidity); Serial.println(" %");
            updateDisplayBasedOnTemperature();
            lastSHT35ReadTime = currentTime;
        } else {
            Serial.println("FAILED TO RED SHT35 DATA!");
        }
    }
}

void initSHT35() {
    if (!sht35.begin(SHT35_I2C_ADDRESS)) {
        Serial.println("COULDN'T FINDSHT35 SENSOR！PLEASE CHECK.");
        while (1) delay(10);
    }
    Serial.println("DETECT SHT35 SENSOR。");
}

void sendPageCommand(int pageNum) {
    displaySerial.print("page ");
    displaySerial.print(pageNum);
    displaySerial.print("\r\n");

    Serial.print("The command has been sent via the soft serial port: page ");
    Serial.println(pageNum);
    Serial.print("Target Interface Condition: ");
    Serial.println(pageNum);
}

void updateDisplayBasedOnTemperature() {
    if (currentTemperature >= TEMP_LOW_RANGE_LOW && currentTemperature <= TEMP_LOW_RANGE_HIGH) {
        if (currentPageOnDisplay != 3) {
            sendPageCommand(3);
            currentPageOnDisplay = 3;
            page0SentForLowTemp = false; 
            Serial.println("TEMPERATURE IS AT 0-5, SWITCH TO PAGE 3.");
        } else {
            Serial.println("TEMPERATURE IS AT 0-5，PAGE IS AT 3, NO REPLACEMENT NEEDED.");
        }
    }
    else if (currentHumidity >= HUMIDITY_LOW_RANGE_LOW && currentHumidity <= HUMIDITY_LOW_RANGE_HIGH) {
        if (currentPageOnDisplay != 2) {
            sendPageCommand(2);
            currentPageOnDisplay = 2;
            page0SentForLowTemp = false;
            Serial.println("HUMIDITY IS AT 40-50%RH,SWITCH TO PAGE 2.");
        } else {
            Serial.println("HUMIDITY IS AT 40-50%RH, PAGE IS AT 2, NO REPLACEMENT NEEDED.");
        }
    }
    else if (currentTemperature >= TEMP_THRESHOLD_LOW && currentTemperature <= TEMP_THRESHOLD_HIGH) {
        if (currentPageOnDisplay != 1) { 
            sendPageCommand(1);
            currentPageOnDisplay = 1;
            page0SentForLowTemp = false; 
            Serial.println("TEMPERATURE IS AT 30-35, SWITCH TO PAGE 1.");
        } else {
            Serial.println("AT PAGE 1, NO REPLACEMENT NEEDED.");
        }
    }
    else {
        if (currentPageOnDisplay != 0 && !page0SentForLowTemp) {
            sendPageCommand(0);
            currentPageOnDisplay = 0;
            page0SentForLowTemp = (currentTemperature < TEMP_THRESHOLD_LOW); 
            Serial.println("TEMPERATURE AND HUMIDITY ARE NOT IN THE RANGE, SWITCH TO PAGE 0.");
        } else if (currentPageOnDisplay == 0 && page0SentForLowTemp) {
            Serial.println("TEMEPRATURE IS LESS THAN 28,PAGE 0 IS SENT WITH NO REPLACEMENT NEEDED.");
        } else if (currentPageOnDisplay == 0) {
            Serial.println("TEMPERATURE AND HUMIDITY ARE NOT IN THE RANGE, SWITCH TO PAGE 0.");
        }
    }
}