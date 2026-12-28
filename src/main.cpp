#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHTesp.h>
#include <time.h>

const char* BROKER = "broker.hivemq.com";
const char* TOPIC  = "harshu/medbox/temp";
const float LIMIT  = 30.0;   // alert limit in C, change as needed
const int   SIZE   = 100;    // readings held while offline

struct Reading { time_t ts; float temp; float hum; };
Reading buf[SIZE];
int head = 0, count = 0;

DHTesp dht;
WiFiClient net;
PubSubClient mqtt(net);

bool testOffline = false;    // type 'o' to fake a network failure
unsigned long lastRead = 0, lastRetry = 0, lastSend = 0;

void store(Reading r) {
  buf[(head + count) % SIZE] = r;
  if (count < SIZE) count++;
  else head = (head + 1) % SIZE;   // full: drop the oldest
}

void readSensor() {
  TempAndHumidity d = dht.getTempAndHumidity();
  if (isnan(d.temperature)) return;
  store({time(nullptr), d.temperature, d.humidity});
  Serial.printf("Read %.1f C | waiting to send: %d\r\n", d.temperature, count);
  if (d.temperature > LIMIT) Serial.println("ALERT: too hot!");
}

void keepConnected() {
  if (testOffline || millis() - lastRetry < 5000) return;
  lastRetry = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Connecting WiFi...");
    WiFi.disconnect();
    WiFi.begin("Wokwi-GUEST", "", 6);
  } else if (!mqtt.connected()) {
    String id = "medbox-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.println(mqtt.connect(id.c_str()) ? "MQTT connected" : "MQTT failed");
  }
}

void sendBuffered() {
  if (!mqtt.connected() || count == 0 || millis() - lastSend < 300) return;
  lastSend = millis();

  Reading r = buf[head];
  char when[25] = "unknown";
  if (r.ts > 1000000000) strftime(when, sizeof(when), "%F %T", localtime(&r.ts));

  char msg[150];
  snprintf(msg, sizeof(msg), "{\"time\":\"%s\",\"temp\":%.1f,\"hum\":%.1f,\"alert\":%s}",
           when, r.temp, r.hum, r.temp > LIMIT ? "true" : "false");

  if (mqtt.publish(TOPIC, msg)) {   // remove only if sent
    head = (head + 1) % SIZE;
    count--;
  Serial.printf("Sent: %s\r\n", msg);
  }
}

void setup() {
  Serial.begin(115200);
  dht.setup(15, DHTesp::DHT22);
  WiFi.begin("Wokwi-GUEST", "", 6);
  configTime(19800, 0, "pool.ntp.org");  // India time
  mqtt.setServer(BROKER, 1883);
}

void loop() {
  if (Serial.read() == 'o') {
    testOffline = !testOffline;
    if (testOffline) { mqtt.disconnect(); WiFi.disconnect(); }
    Serial.println(testOffline ? "--- OFFLINE ---" : "--- ONLINE ---");
  }
  keepConnected();
  mqtt.loop();
 if (millis() - lastRead >= 3000) { lastRead = millis(); readSensor(); }
  sendBuffered();
}