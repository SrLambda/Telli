# Telli en Docker

Desde esta carpeta ejecuta `bash iniciar.sh` con acceso a Docker Compose y OpenSSL.
La primera ejecución descarga imágenes y dependencias. El script conserva las claves generadas.
Abre http://127.0.0.1:8080 y consulta /health o /lecturas. El estado saludable
confirma la suscripción MQTT y acceso de lectura a SQLite. No confirma datos del sensor.
Si falla, revisa `docker compose logs --tail 60 broker api`.
Para detenerlo usa `docker compose down`.

## Conectar la placa más adelante

PruebaDHT11 solo escribe por USB. Para publicar desde la placa hace falta firmware MQTT.
En una LAN privada de confianza, crea .env en esta carpeta con MQTT_BIND=192.168.1.20
sustituyendo el ejemplo por la IP LAN del equipo Docker. Ejecuta de nuevo
`bash iniciar.sh`. Reserva esa IP en el router. No abras puertos en el router.
MQTT en el puerto 1883 transmite datos y credenciales sin cifrado. Usa TLS si la red
no es de confianza. Mantén el panel en localhost.

- Usuario esp32 y contraseña en secrets/esp32. No publiques las claves.
- Tópico telly/habitat/esp32-01/telemetria, sin retención, cada 5 segundos.
- Ejemplo de mensaje `{"temperatura":24,"humedad":60}`.
- La hora corresponde a la recepción en el servidor. No hay recuperación de mensajes perdidos.
- El panel enseña las últimas 60 filas. SQLite conserva todo hasta que se elimine manualmente.
  Vigila el espacio libre.

## Traslado y acceso remoto

Detén Compose antes de copiar la carpeta servidor completa, incluidos datos y secrets,
por un canal privado. Ajusta .env a la IP del nuevo servidor y ejecuta el mismo script.
Actualiza el destino MQTT en la placa. Con SSH ya configurado en el servidor,
desde otro equipo con acceso por LAN o VPN ejecuta
`ssh -N -L 18080:127.0.0.1:8080 usuario@servidor` con tu usuario y dirección reales.
Mientras el túnel esté abierto visita http://127.0.0.1:18080 en ese equipo.
No se instala SSH ni VPN con este despliegue.

## Cloudflare para telly.cfuentes.dev

1. En Zero Trust > Access controls > Applications crea una aplicación Self-hosted
   para todo telly.cfuentes.dev sin restringir la ruta. Configura One-time PIN
   y una política Allow con Include > Emails solo para los correos autorizados.
   Guarda la aplicación antes de conectar el túnel.
2. En Networking > Tunnels crea un túnel Cloudflared llamado telly. En la opción
   Docker copia únicamente el valor posterior a --token. Ejecuta aquí
   `bash tunel.sh` y pégalo en la entrada oculta. Se guarda en .tunel/token.
   Para rotarlo en Cloudflare y reemplazar la copia local usa `bash tunel.sh renovar`.
3. En el túnel abre Routes > Add route > Published application. Elige telly,
   cfuentes.dev, HTTP y panel:8080 sin ruta. El proxy solo permite / y /lecturas.
4. En una ventana privada y desde datos móviles verifica que / y /lecturas
   pidan autenticación. Una vez dentro, /docs y /health deben devolver 404.
   Si ves datos sin autenticar, detén el túnel y revisa Access.
5. Para detener el acceso remoto usa `docker compose --profile remoto stop cloudflared`.
   Para detener todo usa `docker compose --profile remoto down`. Para arrancar
   de nuevo ejecuta `bash tunel.sh` con el mismo usuario. Al migrar, detén el
   conector antiguo y protege .tunel como las claves del broker.
