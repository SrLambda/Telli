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

## Despliegue manual desde GitHub Actions

El workflow Telli - Desplegar servidor ejecuta la validación y el despliegue en
el runner Linux `cfuentes` en 192.168.88.245/24. En Settings → Actions → Runners,
asigna la etiqueta personalizada `cfuentes` únicamente a ese runner y conserva
`self-hosted` y `linux`. Sin esa etiqueta el trabajo queda en cola. El usuario del
servicio necesita Python 3, g++, Docker con Compose, Bash, ip, curl y OpenSSL. Restringe el
entorno production a main en GitHub y limita quién puede modificar los workflows.
El runner con acceso a Docker tiene privilegios sobre el servidor. La CI de pushes y
ejecuciones manuales en main usa cfuentes. Las pull requests y las ejecuciones
manuales de otras ramas usan ubuntu-latest. Protege main y limita quién puede
escribir en esa rama. Un push valida el código sin desplegarlo.

En Settings → Environments → production define la variable MQTT_BIND con
192.168.88.245 y el secreto CLOUDFLARE_TUNNEL_TOKEN con el token del túnel.

Antes del primer despliegue,
copia por SSH el archivo local servidor/secrets/esp32 a
~/telli-produccion/secrets/esp32 del usuario del runner con permisos 600.
Crea el directorio con permisos 700. El despliegue se detiene si falta la clave
de la placa. La clave de la API se genera en el servidor si no existe.
El historial SQLite empieza vacío. No copies una base activa sin una copia
consistente. El usuario del runner debe conservar el mismo HOME entre ejecuciones.

En Actions elige Telli - Desplegar servidor, Run workflow y main.
El proyecto Compose telli-produccion guarda datos y claves fuera del checkout,
en ~/telli-produccion. Publica MQTT en la IP LAN y la API en 127.0.0.1:8080.
El trabajo comprueba /health y /lecturas. No cambia la placa.
Deja activar_tunel desmarcado para mantener Cloudflare sin cambios. Tras detener
el conector antiguo, vuelve a ejecutar el workflow con la opción marcada para
instalar o renovar el token en .tunel/token (600) y arrancar el conector.
Comprueba la autenticación en una ventana privada y verifica las lecturas.
La migración del historial, el cambio del broker en el firmware y el traslado
del túnel se hacen por separado. Evita conectar el túnel nuevo mientras el
anterior siga activo para no repartir las visitas entre dos bases distintas.

### Primera migración a telli@192.168.88.245

Desde la raíz del proyecto, verifica primero el acceso SSH del usuario telli y que
Docker funcione para ese usuario. Publica el workflow antes de detener el servicio.
En lugar de copiar la clave manualmente, ejecuta los dos comandos siguientes para
trasladar también el historial. La captura se interrumpe hasta reprogramar la placa.

```bash
docker compose -f servidor/compose.yaml --profile remoto down
bash servidor/migrar.sh
```

El script usa SSH y conserva los originales. Si ya existe la clave o la base
en destino, se detiene. Tras desplegar desde main con activar_tunel, ejecuta
`python conectar.py --broker 192.168.88.245` con el ESP32 conectado al PC.
Este modo omite Docker local. Verifica que se reciban lecturas nuevas.
