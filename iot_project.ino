#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

#define SS_PIN 10
#define RST_PIN 9

MFRC522 mfrc522(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);   // Try 0x3F if 0x27 doesn't work

Servo myServo;

const int irSensorPin = 7;
const int servoPin = 6;

int totalAmount = 0;
int cardCount = 0;
const int maxCards = 3;

void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();

  lcd.init();
  lcd.backlight();

  myServo.attach(servoPin);
  pinMode(irSensorPin, INPUT);
  myServo.write(0);   // Lid closed

  lcd.setCursor(0, 0);
  lcd.print("Smart Billing");
  lcd.setCursor(0, 1);
  lcd.print("System Starting...");
  delay(2000);
  lcd.clear();
}

void loop() {

  if (cardCount >= maxCards) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Total Amount:");
    lcd.setCursor(0, 1);
    lcd.print("Rs. ");
    lcd.print(totalAmount);
    while (1);
  }

  lcd.setCursor(0, 0);
  lcd.print("Scan Card ");
  lcd.print(cardCount + 1);
  lcd.setCursor(0, 1);
  lcd.print("Waiting...       ");

  if (!mfrc522.PICC_IsNewCardPresent() ||
      !mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  String readString = readRFIDData();

  if (readString.length() > 0) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Reading...");
    delay(1000);

    int commaIndex = readString.indexOf(',');
    String item = readString.substring(0, commaIndex);
    int price = readString.substring(commaIndex + 1).toInt();

    totalAmount += price;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Item: " + item);
    lcd.setCursor(0, 1);
    lcd.print("Price: Rs.");
    lcd.print(price);

    Serial.println("Item: " + item);
    Serial.println("Price: " + String(price));
    Serial.println("------------");

    cardCount++;
    delay(2000);
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Place Hand Near");
    lcd.setCursor(0, 1);
    lcd.print("Box to Open Lid");

    unsigned long startTime = millis();
    while (millis() - startTime < 5000) {
      int sensorValue = digitalRead(irSensorPin);
      if (sensorValue == LOW) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Opening Box...");
        myServo.write(90);
        delay(2000);
        myServo.write(0);
        lcd.clear();
        break;
      }
    }
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

String readRFIDData() {
  String result = "";
  byte buffer[18];
  byte size = sizeof(buffer);
  byte block = 1;

  MFRC522::MIFARE_Key key;
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }

  MFRC522::StatusCode status;
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    block,
    &key,
    &(mfrc522.uid)
  );

  if (status != MFRC522::STATUS_OK) {
    Serial.println("Auth failed");
    return "";
  }

  status = mfrc522.MIFARE_Read(block, buffer, &size);
  if (status != MFRC522::STATUS_OK) {
    Serial.println("Read failed");
    return "";
  }

  for (int i = 0; i < 16; i++) {
    if (buffer[i] != 0 && buffer[i] != 255) {
      result += (char)buffer[i];
    }
  }

  return result;
}
