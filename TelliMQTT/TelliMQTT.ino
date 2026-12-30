#include <WiFi.h>
#include <DHT.h>
#include <mqtt_client.h>
#include <atomic>
#include "config.h"  // Generado en un directorio temporal por conectar.py

DHT sensor(27, DHT11);
esp_mqtt_client_handle_t cliente = nullptr;
std::atomic<bool> conectado(false);
uint32_t ultima = 0, intento = 0;

void evento(void*, esp_event_base_t, int32_t id, void*) {
  if (id == MQTT_EVENT_CONNECTED) {
    conectado = true;
    Serial.println("MQTT conectado");
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    conectado = false;
    Serial.println("MQTT desconectado. Reintentando...");
  }
}

void setup() {
  Serial.begin(115200);
  sensor.begin();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(RED, CLAVE);
}

void loop() {
  delay(20);
  uint32_t ahora = millis();
  if (!WiFi.isConnected() && ahora - intento >= 20000) {
    intento = ahora;
    WiFi.reconnect();
  }
  if (ahora - ultima < 5000) return;
  ultima = ahora;
  if (WiFi.isConnected() && !cliente) {
    Serial.print("WiFi conectado. IP de la placa: ");
    Serial.println(WiFi.localIP());
    esp_mqtt_client_config_t cfg = {};
    cfg.broker.address.uri = URI;
    cfg.credentials.username = "esp32";
    cfg.credentials.authentication.password = TOKEN;
    cliente = esp_mqtt_client_init(&cfg);
    if (cliente && (esp_mqtt_client_register_event(cliente, MQTT_EVENT_ANY, evento, nullptr) != ESP_OK ||
                    esp_mqtt_client_start(cliente) != ESP_OK)) {
      esp_mqtt_client_destroy(cliente);
      cliente = nullptr;
    }
  }
  float h = sensor.readHumidity(), t = sensor.readTemperature();
  if (!isfinite(h) || !isfinite(t)) {
    Serial.println("Sin lectura del DHT11");
    return;
  }
  char datos[96];
  snprintf(datos, sizeof datos, "{\"temperatura\":%.1f,\"humedad\":%.1f}", t, h);
  Serial.print(datos);
  if (!WiFi.isConnected()) Serial.println(" | Sin WiFi");
  else if (!conectado) Serial.println(" | Esperando MQTT");
  else {
    int resultado = esp_mqtt_client_publish(cliente, "telly/habitat/esp32-01/telemetria", datos, 0, 0, 0);
    Serial.println(resultado < 0 ? " | Error MQTT" : " | Enviado");
  }
}
