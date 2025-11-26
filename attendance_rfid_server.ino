// ---------------- Blynk Config ----------------
#define BLYNK_TEMPLATE_ID   "TMPL6ZaB_xl34"
#define BLYNK_TEMPLATE_NAME "AttendanceSensor"
#define BLYNK_AUTH_TOKEN    "xAFFO9F_Mh8Qw6RapmzIvreQ1afIEWT6"

// Arduino UNO R4 WiFi sketch
#include <SPI.h>
#include <MFRC522.h>
#include <WiFiS3.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BlynkSimpleWifi.h>

// ---------------- WiFi ----------------
const char WIFI_SSID[] = "ZOEHANGE";       // your Wi-Fi
const char WIFI_PASS[] = "1234567890";     // your Wi-Fi password

// --- Pins ---
#define SS_PIN 10
#define RST_PIN 9
MFRC522 mfrc522(SS_PIN, RST_PIN);

#define LED_R 2
#define LED_G 5
#define LED_B 3
#define BUZZER 6

Adafruit_SSD1306 display(128,64,&Wire,-1);

// ---------------- Functions ----------------
void setLED(bool r,bool g,bool b){
  digitalWrite(LED_R,r);
  digitalWrite(LED_G,g);
  digitalWrite(LED_B,b);
}

void showOLED(String line1,String line2=""){
  display.clearDisplay();
  display.setCursor(0,0);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.println(line1);
  if(line2!="") display.println(line2);
  display.display();
}

void handleAttendance(String name,String uid,bool success){
  if(success){
    setLED(0,1,0);
    tone(BUZZER,2000,400);
  } else {
    setLED(1,0,0);
    tone(BUZZER,500,700);
  }
  showOLED("ID:"+uid,"Name:"+name);
  delay(1500);
  setLED(0,0,1);
  showOLED("System Ready");
}

void sendToBlynk(String id, String name, bool success){
  Blynk.virtualWrite(V0, id);
  Blynk.virtualWrite(V1, name);
  Blynk.virtualWrite(V2, success ? "Success" : "Fail"); // send text instead of 1/0
}


// ---------------- Setup ----------------
void setup(){
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();

  pinMode(LED_R,OUTPUT);
  pinMode(LED_G,OUTPUT);
  pinMode(LED_B,OUTPUT);
  pinMode(BUZZER,OUTPUT);

  if(!display.begin(SSD1306_SWITCHCAPVCC,0x3C)) while(1);

  showOLED("Connecting WiFi...");
  WiFi.begin(WIFI_SSID,WIFI_PASS);
  unsigned long start = millis();
  while(WiFi.status()!=WL_CONNECTED && millis()-start<20000){
    delay(500); Serial.print(".");
  }

  if(WiFi.status()==WL_CONNECTED){
    Serial.println("\nWiFi connected");
    showOLED("WiFi connected",WiFi.localIP().toString());
  } else {
    Serial.println("\nWiFi failed!");
    showOLED("WiFi failed");
    while(true);
  }

  Blynk.begin(BLYNK_AUTH_TOKEN,WIFI_SSID,WIFI_PASS);

  setLED(0,0,1);
  showOLED("System Ready");
}

// ---------------- Loop ----------------
void loop(){
  Blynk.run();

  if(mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()){
    String uid="";
    for(byte i=0;i<mfrc522.uid.size;i++) uid+=String(mfrc522.uid.uidByte[i],HEX);
    uid.toUpperCase();
    Serial.println(uid); // send UID to Python
    setLED(0,0,1);
    showOLED("RFID Scanned:",uid);
    mfrc522.PICC_HaltA();
    delay(500);
  }

  // Serial from Python
  if(Serial.available()){
    String msg=Serial.readStringUntil('\n'); msg.trim();
    if(msg.startsWith("SUCCESS:") || msg.startsWith("FAIL:")){
      bool success = msg.startsWith("SUCCESS:");
      int p1 = msg.indexOf("|");
      String name = success ? msg.substring(8,p1) : msg.substring(5,p1);
      int p2 = msg.indexOf("|",p1+1);
      String uid = msg.substring(p1+1,p2);
      handleAttendance(name,uid,success);
      sendToBlynk(uid,name,success);
    }
  }
}
