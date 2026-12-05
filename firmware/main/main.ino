#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// Wi-Fi、MQTT 帳密與根憑證放在 secrets.h（不進 git）。第一次請複製 secrets.example.h 成 secrets.h 再填值
#include "secrets.h"

const int PIN_OPEN  = 26;
const int PIN_CLOSE = 27;
const int PIN_STOP  = 14;

WiFiClientSecure wifiClient;
PubSubClient mqttClient(wifiClient);

void triggerRelay(int pin) {
  digitalWrite(pin, LOW);   // Active LOW：拉低觸發繼電器
  delay(500);
  digitalWrite(pin, HIGH);  // 放開
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.println("收到訊息: " + msg);

  if      (msg == "open")  triggerRelay(PIN_OPEN);
  else if (msg == "close") triggerRelay(PIN_CLOSE);
  else if (msg == "stop")  triggerRelay(PIN_STOP);
  else return;

  Serial.println("動作執行完畢");
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("連線 MQTT...");
    String clientId = "ESP32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println("成功");
      mqttClient.subscribe(MQTT_TOPIC);
    } else {
      Serial.println("失敗，5秒後重試");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("連線 Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  pinMode(PIN_OPEN,  OUTPUT); digitalWrite(PIN_OPEN,  HIGH);
  pinMode(PIN_CLOSE, OUTPUT); digitalWrite(PIN_CLOSE, HIGH);
  pinMode(PIN_STOP,  OUTPUT); digitalWrite(PIN_STOP,  HIGH);

  wifiClient.setCACert(MQTT_ROOT_CA);  // 驗證 broker 憑證，不接受冒充的伺服器
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(onMessage);

  connectMQTT();
}

void loop() {
  if (!mqttClient.connected()) connectMQTT();
  mqttClient.loop();
}
