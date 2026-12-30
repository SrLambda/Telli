// MonitorTortuga | ESP32 Dev Module clásico + DHT11 a 3V3
// Solo monitoriza el aire. Sin relés, calefacción ni humidificación.
// Instala "DHT sensor library" de Adafruit y "Adafruit Unified Sensor".
#include <Arduino.h>
#include <DHT.h>
#include <esp_timer.h>
#include "Registro.h"

// 1. Ajustes del prototipo. Deja NAN mientras no tengas una pauta.
// Para activar los límites sustituye los cuatro NAN por números con punto.
//                            T mín, T máx, HR mín, HR máx
constexpr Limites LIMITES = { NAN,   NAN,   NAN,    NAN };
constexpr bool ANODO_COMUN = false; // true para RGB con común a 3V3.
constexpr bool CON_SONIDO = false;  // true solo con el circuito NPN de la guía.
#define PANEL_WIFI 1                // 0 para usar solamente USB y alertas locales.

// 2. Pines GPIO, no posiciones en el conector.
constexpr uint8_t DATO = 27, ROJO = 25, VERDE = 26, AZUL = 33;
constexpr uint8_t BOTON = 32, ZUMBADOR = 23;
constexpr uint32_t PERIODO_MS = 5000;
DHT dht(DATO, DHT11);
Registro registro;
Silencio silencio;
uint32_t ultimaMuestra = 0;

#if PANEL_WIFI
#include "Panel.h"  // Red privada del ESP32 y página de solo lectura.
#endif

void color(bool r, bool v, bool a) {
  digitalWrite(ROJO, r != ANODO_COMUN);
  digitalWrite(VERDE, v != ANODO_COMUN);
  digitalWrite(AZUL, a != ANODO_COMUN);
}

void indicar(Estado e) {
  switch (e) {
    case Estado::NORMAL:      color(0, 1, 0); break;
    case Estado::FUERA:       color(1, 0, 0); break;
    case Estado::FALLO:       color(1, 0, 1); break;
    case Estado::CONFIG:
    case Estado::REINTENTO:   color(1, 1, 0); break;
    default:                  color(0, 0, 1); break;
  }
}

bool nuevaPulsacion(uint32_t ahora) {
  static bool anterior = HIGH, estable = HIGH;
  static uint32_t cambio = 0;
  bool pin = digitalRead(BOTON);
  if (pin != anterior) { anterior = pin; cambio = ahora; }
  if (pin != estable && ahora - cambio >= 40) {
    estable = pin;
    return estable == LOW;
  }
  return false;
}

void avisar(uint32_t ahora) {
  const bool alarma = registro.actual.alarma;
  silencio.actualizar(ahora, alarma, nuevaPulsacion(ahora));
  static bool sonando = false;
  static uint32_t inicio = 0;
  const bool habilitado = CON_SONIDO && alarma && !silencio.activo;
  if (habilitado && !sonando) inicio = ahora;
  sonando = habilitado;
  // Un pulso corto cada 10 s, sin bloquear la lectura ni el botón.
  digitalWrite(ZUMBADOR, habilitado && ((ahora - inicio) % 10000 < 130));
}

void medir() {
  const float h = dht.readHumidity();
  const float t = dht.readTemperature(); // Reutiliza la misma trama del DHT11.
  const uint32_t seg = esp_timer_get_time() / 1000000ULL;
#if PANEL_WIFI
  portENTER_CRITICAL(&candado);
#endif
  registro.tomar(seg, t, h, LIMITES);
#if PANEL_WIFI
  portEXIT_CRITICAL(&candado);
#endif
  const Lectura &a = registro.actual;
  indicar(a.estado);
  Serial.printf("%lu s | ", (unsigned long)seg);
  if (isfinite(a.t)) Serial.printf("%.1f C | %.1f %% HR | ", a.t, a.h);
  else Serial.print("-- C | -- % HR | ");
  Serial.printf("%s%s\n", texto(a.estado), a.alarma ? " | ALERTA" : "");
}

void setup() {
  Serial.begin(115200);
  pinMode(ROJO, OUTPUT);
  pinMode(VERDE, OUTPUT);
  pinMode(AZUL, OUTPUT);
  pinMode(BOTON, INPUT_PULLUP);
  pinMode(ZUMBADOR, OUTPUT);
  digitalWrite(ZUMBADOR, LOW);
  indicar(Estado::INICIO);
  dht.begin();
  if (LIMITES.vacios()) Serial.println("Solo medición y detección de fallos.");
  else if (!LIMITES.validos()) Serial.println("Revisa los cuatro límites.");
#if PANEL_WIFI
  iniciarPanel();
#endif
  ultimaMuestra = millis();
}

void loop() {
  const uint32_t ahora = millis();
  if (ahora - ultimaMuestra >= PERIODO_MS) {
    ultimaMuestra = ahora;
    medir();
  }
  avisar(millis());
#if PANEL_WIFI
  if (Serial.available() && Serial.read() == '?') mostrarRed();
#endif
  delay(5); // Cede tiempo al sistema. La medición sigue su propio intervalo.
}
