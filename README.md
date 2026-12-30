# Telli

Monitor de temperatura y humedad con ESP32, DHT11 y un panel web.
Este repositorio reúne el firmware, el servidor y las pruebas.

- [Prueba de mesa y monitor autónomo](LEEME.md)
- [Firmware MQTT](TelliMQTT/TelliMQTT.ino) para el DHT11 en GPIO27
- [Servidor y acceso remoto](servidor/README.md) con Mosquitto, FastAPI y SQLite
- [Validaciones de GitHub Actions](.github/workflows/ci.yml)

Para empezar, configura el servidor con `bash servidor/iniciar.sh`. Con la placa
conectada, `python conectar.py` prepara las credenciales temporales de compilación
y pide confirmación antes de reemplazar el firmware. El panel local se abre en
http://127.0.0.1:8080.

## Compatibilidad del despliegue

El nombre del proyecto es Telli. Se conservan el proyecto Compose `telly`, la
base `telly.sqlite`, el prefijo MQTT `telly/` y el dominio `telly.cfuentes.dev`
para seguir usando los contenedores, los datos y la placa ya instalada.
Mantén la ruta de la carpeta mientras Docker use sus montajes locales.

Las pruebas de CI no despliegan cambios. La incorporación de Telegraf, InfluxDB
y Grafana queda pendiente.
