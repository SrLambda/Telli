// Prueba de mesa. ESP32 Dev Module clásico y DHT11.
// VCC a 3V3, DATA/S a GPIO27 y GND a GND. Lee las etiquetas.
// Si es el sensor sin módulo, añade 10 kΩ entre DATA y 3V3.
// Instala DHT sensor library de Adafruit y Adafruit Unified Sensor.

#include <DHT.h>

DHT sensor(27, DHT11);

void setup() {
  Serial.begin(115200);
  sensor.begin();
  Serial.println("Prueba DHT11 | Aire | GPIO27");
  delay(2500);  // Estabilización inicial.
}

void loop() {
  float humedad = sensor.readHumidity();
  float temperatura = sensor.readTemperature();

  if (isnan(humedad) || isnan(temperatura)) {
    Serial.println("Sin lectura. Revisa el cableado con el USB desconectado.");
  } else {
    Serial.printf("Aire: %.1f C | Humedad: %.1f %% HR\n", temperatura, humedad);
  }
  delay(5000);  // Prueba simple. El monitor completo usa un temporizador.
}
