# Monitor ambiental para la caja de recuperación

Prototipo de bajo voltaje con el DHT11 del kit LAFVIN y una placa de desarrollo USB con módulo ESP32-WROOM-32D clásico. Se alimenta únicamente desde el puerto USB de la placa. Si tienes el módulo desnudo, una placa de otra familia o una serigrafía distinta, confirma primero el modelo, la alimentación y los pines disponibles.

## Empieza por aquí

1. Lee la página 1 de la guía. Con el USB desconectado, une el DHT11 de tres pines por sus etiquetas. VCC va a 3V3, DATA o S a GPIO27 y GND a GND. Nunca lleves 5 V a un GPIO. Si el DHT11 tiene cuatro patas, consulta la variante indicada en la guía. Tiende cables cortos y prueba primero sobre la mesa.
2. En Arduino IDE instala el paquete **esp32 de Espressif Systems** y selecciona **ESP32 Dev Module** y tu puerto. Si el gestor de placas no lo encuentra, agrega [el índice estable](https://espressif.github.io/arduino-esp32/package_esp32_index.json) en las preferencias de URLs adicionales. En el gestor de bibliotecas instala **DHT sensor library** de Adafruit y **Adafruit Unified Sensor**.
3. Abre PruebaDHT11/PruebaDHT11.ino, sube el programa y abre el monitor serie a 115200 baudios. Comprueba varias lecturas y contrástalas con un instrumento independiente.
4. Abre MonitorTortuga/MonitorTortuga.ino y súbelo en lugar del programa inicial. Deja Registro.h y Panel.h junto al archivo principal. Los tres cables bastan para el panel y el CSV.
5. Envía el carácter de interrogación ASCII ? por el monitor serie. Elige la red Tortuga-ESP32 en el celular, introduce la clave de este arranque y mantén la conexión aunque aparezca el aviso de red sin Internet. Abre la dirección HTTP impresa por la placa, generalmente http://192.168.4.1/. Si compartes el registro serie, oculta la clave.
6. Simula el fallo con la caja vacía según la página 4. Con la alimentación desconectada, mueve el montaje a la caja y protege todas las conexiones. Haz la prueba de día y noche. Descarga el CSV antes de reiniciar, desconectar o volver a cargar código.

La foto de la caja vacía muestra la distribución general. Para el montaje final, sigue el esquema de la guía. Eleva la sonda sobre el piso y protégela con una cubierta ventilada al nivel del caparazón, lejos de salpicaduras y completamente fuera del alcance de la tortuga. No dejes cables ni adhesivos accesibles. No sumerjas el DHT11 ni lo expongas a condensación. Si el aire está saturado o el sensor se moja, no confíes en la lectura.

## Cómo modificarlo

- En MonitorTortuga.ino, setup() inicia la placa, el sensor y la red. loop() mantiene el botón y los avisos activos mientras se programa una lectura cada 5 s. El servidor web atiende las consultas en una tarea del sistema.
- En LIMITES deja los cuatro NAN hasta que el cirujano indique los intervalos de temperatura del aire y humedad relativa. Para habilitarlos, reemplaza los cuatro por los valores de tu pauta en el orden Tmin, Tmax, HRmin, HRmax, sin unidades y con punto decimal. No introduzcas temperaturas del agua. Una configuración parcial muestra un aviso y desactiva la comparación.
- El LED RGB externo es opcional. Usa una resistencia de 330 ohmios en cada color. No se presupone el orden de las patas. La página 3 detalla polaridad, circuito del pulsador y etapa con transistor para el zumbador activo.
- CON_SONIDO viene en false. Si confirmas la compatibilidad del zumbador y armas la etapa de la guía, cámbialo a true y prueba el aviso lejos del animal. Asígnale un lugar donde lo oiga la persona a cargo. El botón entre GPIO32 y GND solo silencia el zumbador.
- PANEL_WIFI en 0 apaga la red y el servidor. El monitor serie, los indicadores y el aviso local siguen funcionando. El CSV se descarga únicamente en el modo con panel.
- Los cambios del archivo requieren volver a compilar y subir. Guarda primero los datos.
- La tarjeta no envía notificaciones al celular en segundo plano. El panel se consulta en el navegador mientras estés conectado a la red del ESP32. La clave se genera al arrancar. Cualquier dispositivo con acceso a esa red puede consultar el panel y el CSV.

## Cómo leer el CSV

El panel muestra cada lectura nueva y contadores desde el arranque. El CSV agrupa los datos en hasta 1440 intervalos de un minuto en RAM. Con la caja encendida durante más de un día se sobrescriben los minutos más antiguos. En el primer y último minuto puede haber menos de 12 muestras. Reiniciar interrumpe la prueba y elimina el registro.

| Columna | Significado |
| --- | --- |
| minuto | Minuto desde el arranque, comenzando en 0. No representa la hora local. |
| t_min_C, t_max_C | Extremos de las lecturas válidas del aire en grados Celsius. |
| hr_min_pct, hr_max_pct | Extremos de la humedad relativa en porcentaje. |
| validas, fallidas | Número de lecturas válidas y fallidas durante ese minuto. |
| fuera_de_rango | Lecturas válidas fuera de los límites activos. Con los límites desactivados siempre vale cero. |

El separador de columnas es la coma y el decimal es el punto. Si un minuto solo contiene fallos, sus cuatro campos de medición quedan vacíos. No interpretes un cero en fuera_de_rango como garantía de bienestar.

## Si algo falla

| Síntoma | Acción |
| --- | --- |
| No aparece el puerto | Comprueba que el cable USB transmite datos y que seleccionaste la placa y el puerto correctos. |
| No encuentra DHT.h | Instala la biblioteca de Adafruit indicada arriba y sus dependencias. |
| Falla la lectura | Sin alimentación, revisa la serigrafía, GND común, GPIO27, el cable y la resistencia de la página 1. Si tu módulo exige 5 V, no lo conectes directamente. |
| El celular no abre el panel | Comprueba que sigue en la red Tortuga-ESP32, que usas HTTP y que la clave sigue vigente. Si la placa reinició, consulta de nuevo la clave. |
| El LED invierte los colores | Revisa primero los terminales R, G, B y COM del componente. Ajusta ANODO_COMUN de acuerdo con la guía. |

## Alcance y pruebas

Se compiló para esp32:esp32:esp32, core 3.3.13, DHT sensor library 1.4.7 y Adafruit Unified Sensor 1.2.0. Se comprobó la compilación del monitor con y sin panel. Las pruebas de lógica se ejecutaron en PC con datos simulados, incluidos 25 h de registro circular, fallos, recuperación, límites, exportación de filas y silencio. Puedes repetirlas desde el directorio del proyecto en Linux con el comando siguiente.

    g++ -std=c++17 pruebas/registro.cpp -o /tmp/prueba_caja && /tmp/prueba_caja

No se ha probado en tu hardware. Esta herramienta solo supervisa el aire en un punto. No mide la temperatura del agua o de las superficies, no comprueba UVB ni controla equipos de red eléctrica. Una lectura estable no descarta un sensor descalibrado. Consulta con el cirujano los objetivos ambientales, la hidratación y el acceso al agua después de la intervención.
