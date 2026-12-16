/*
  Mini AI Answer Robot - ESP32 firmware
  Hold the button -> 4 s of audio recorded from the MAX9814 -> server converts
  it to text -> offline commands are checked locally, otherwise the AI server
  answers -> answer shown on the OLED and spoken through the speaker (DAC pin).

  Libraries: Adafruit SSD1306, Adafruit GFX, ArduinoJson.
  Speaker: GPIO25 (DAC1) -> small audio amplifier -> speaker.
  Set Wi-Fi and server address in secrets.h (copy secrets.example.h).
*/
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define MIC_PIN      34   // MAX9814 OUT
#define BUTTON_PIN   4    // push button to GND
#define DAC_PIN      25   // speaker amplifier input
#define SAMPLE_RATE  8000
#define REC_SECONDS  4
#define REC_SAMPLES  (SAMPLE_RATE * REC_SECONDS)

Adafruit_SSD1306 oled(128, 32, &Wire, -1);  // SSD1306 128x32, I2C (SDA 21, SCL 22)
uint8_t *audioBuf;

void show(const String &text) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print(text.substring(0, 84));  // 4 lines x 21 chars
  oled.display();
}

void recordAudio() {
  unsigned long next = micros();
  for (int i = 0; i < REC_SAMPLES; i++) {
    audioBuf[i] = analogRead(MIC_PIN) >> 4;  // 12-bit -> 8-bit unsigned
    next += 1000000UL / SAMPLE_RATE;
    while ((long)(micros() - next) < 0) {}
  }
}

String postJson(const String &path, const String &body, bool isAudio) {
  HTTPClient http;
  http.begin(String(SERVER_URL) + path);
  http.setTimeout(20000);
  int code;
  if (isAudio) {
    http.addHeader("Content-Type", "application/octet-stream");
    code = http.POST(audioBuf, REC_SAMPLES);
  } else {
    http.addHeader("Content-Type", "application/json");
    code = http.POST(body);
  }
  String res = (code == 200) ? http.getString() : "";
  http.end();
  return res;
}

String jsonField(const String &payload, const char *key) {
  JsonDocument doc;
  if (deserializeJson(doc, payload)) return "";
  return String((const char *)(doc[key] | ""));
}

// Predefined commands that work without the AI server.
String offlineReply(String q) {
  q.toLowerCase();
  if (q.indexOf("hello") >= 0 || q.indexOf("hi") == 0) return "Hello! I am your mini AI robot.";
  if (q.indexOf("your name") >= 0) return "I am the Mini AI Answer Robot.";
  if (q.indexOf("help") >= 0) return "Ask me any question and I will answer.";
  if (q.indexOf("thank") >= 0) return "You are welcome!";
  return "";
}

void speak(const String &text) {
  JsonDocument doc;
  doc["text"] = text;
  String body;
  serializeJson(doc, body);
  HTTPClient http;
  http.begin(String(SERVER_URL) + "/tts");
  http.addHeader("Content-Type", "application/json");
  if (http.POST(body) == 200) {
    WiFiClient *s = http.getStreamPtr();
    int left = http.getSize();
    while (http.connected() && left > 0) {
      if (s->available()) {
        dacWrite(DAC_PIN, s->read());
        left--;
        delayMicroseconds(110);  // ~8 kHz playback
      }
    }
  }
  dacWrite(DAC_PIN, 0);
  http.end();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  audioBuf = (uint8_t *)malloc(REC_SAMPLES);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  show("Connecting WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) delay(300);
  show("Hold button\nand ask me!");
}

void loop() {
  if (digitalRead(BUTTON_PIN) != LOW) return;

  show("Listening...");
  recordAudio();
  show("Thinking...");

  String question = jsonField(postJson("/stt", "", true), "text");
  if (question.length() == 0) {
    show("Sorry, I did not\ncatch that.");
    delay(1500);
    show("Hold button\nand ask me!");
    return;
  }

  String answer = offlineReply(question);
  if (answer.length() == 0) {
    JsonDocument doc;
    doc["q"] = question;
    String body;
    serializeJson(doc, body);
    answer = jsonField(postJson("/ask", body, false), "answer");
    if (answer.length() == 0) answer = "AI server not reachable.";
  }

  show(answer);
  speak(answer);
  delay(500);
  show("Hold button\nand ask me!");
}
