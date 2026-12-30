#pragma once
// El servidor HTTP del ESP32 corre en su propia tarea. Solo lee copias.
// No publica credenciales, no controla salidas y no requiere Internet.
#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_random.h>

portMUX_TYPE candado = portMUX_INITIALIZER_UNLOCKED;
static httpd_handle_t servidor = nullptr;
static const char NOMBRE_RED[] = "Tortuga-ESP32";
static char clave[17];

static const char PAGINA[] PROGMEM = R"HTML(<!doctype html>
<html lang="es"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Monitor de la caja</title>
<style>
*{box-sizing:border-box}body{background:#f4f1e9;color:#153c39;font:16px/1.4 system-ui,sans-serif;margin:0}
main{max-width:620px;margin:auto;padding:28px 18px}header,.fila{display:flex;gap:10px;align-items:center;justify-content:space-between}
header{font-size:.78rem;letter-spacing:.11em;font-weight:750}h1{font-size:clamp(1.65rem,7vw,2.3rem);line-height:1.12;letter-spacing:-.04em;margin:23px 0 18px}
section{background:#103f3b;color:#fffdf7;border-radius:20px;padding:20px}#estado{border-radius:7px;font-weight:650;background:#ecdfab;color:#222b21;display:inline-block;padding:5px 10px;font-size:.88rem}
.medir{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:24px 0 14px}
.medir strong{font-size:clamp(1.9rem,10vw,3.8rem);font-weight:550;letter-spacing:-.045em;font-variant-numeric:tabular-nums}
small,.medir div{font-size:.92rem}small{color:#416460}section small{display:block;color:#cae4dd}
.fila{padding:12px 1px;border-bottom:1px solid #c8d3c9;font-size:.94rem}.fila b{text-align:right}
h2{font-size:1.08rem;margin:22px 0 0}a{display:block;text-align:center;border:1.6px solid #18504a;font-weight:650;border-radius:11px;text-decoration:none;color:#10493f;padding:12px;margin:21px 0 9px}
p{font-size:.92rem;margin:14px 0}#aviso{font-weight:600;font-size:.95rem;color:#ffe0a4}
</style>
<main><header><svg width="59" height="37" viewBox="0 0 76 46" aria-hidden="true">
<g fill="#34816a"><ellipse cx="14" cy="10" rx="10" ry="5" transform="rotate(24 14 10)"/>
<ellipse cx="14" cy="36" rx="10" ry="5" transform="rotate(-24 14 36)"/>
<ellipse cx="49" cy="9" rx="11" ry="6" transform="rotate(-25 49 9)"/>
<ellipse cx="49" cy="37" rx="11" ry="6" transform="rotate(25 49 37)"/>
<ellipse cx="63" cy="23" rx="12" ry="8"/></g>
<ellipse cx="31" cy="23" rx="25" ry="18" fill="#174b43" stroke="#f4f1e9" stroke-width="2"/>
<path d="M18 23L25 12H38L45 23L38 34H25Z M18 23H8 M45 23H54" stroke="#a9d0a7" stroke-width="2" fill="none"/>
<circle cx="68" cy="21" r="1.6" fill="#12332e"/><path d="M59 20H64" stroke="#ff815b" stroke-width="3"/></svg>
ESP32 · RED LOCAL</header><h1>Ambiente de la caja</h1>
<section><span id="estado" role="status">Conectando…</span>
<div class="medir"><div>Aire<br><strong id="t">—</strong> °C</div>
<div>Humedad<br><strong id="h">—</strong> %</div></div>
<small id="edad">Esperando la primera lectura</small><div id="aviso"></div></section>
<h2>Desde el encendido</h2>
<div class="fila">Lecturas válidas<b id="ok">—</b></div>
<div class="fila">Lecturas fallidas<b id="fallos">—</b></div>
<div class="fila">Registro en memoria<b id="reg">—</b></div>
<p id="lim"></p><a href="/registro.csv" download>Descargar registro CSV</a>
<small>Hasta 24 h en memoria. Guarda el archivo antes de reiniciar o cortar la corriente.</small>
<p>Este sensor mide el aire en un punto. No mide el agua ni controla el clima.</p></main>
<script>
const el=id=>document.getElementById(id);
function valor(k,v){el(k).textContent=v}
function borrar(mensaje){
 for(const k of ['t','h','ok','fallos','reg'])valor(k,'—');
 valor('estado',mensaje);el('estado').style.background='#ffb49a';
 valor('edad','Sin datos actuales');valor('aviso','Comprueba el ESP32 y su red Wi-Fi.');valor('lim','')
}
function numero(x){return x===null?'—':x.toFixed(1).replace('.',',')}
async function leer(){
 const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),3500);
 try{
  const r=await fetch('/estado',{cache:'no-store',signal:ctrl.signal});
  if(!r.ok)throw Error();
  const d=await r.json();
  if(d.edad>12){borrar('Lectura atrasada');return}
  valor('t',numero(d.t));valor('h',numero(d.h));valor('estado',d.estado);
  el('estado').style.background=d.alarma||d.codigo===3||d.codigo===5?'#ffb49a':
   d.codigo===2?'#bcf0bb':d.codigo===1?'#bddffa':'#ecdfab';
  valor('edad',d.codigo===0?'Esperando la primera lectura':'Último intento hace '+d.edad+' s · Cada 5 s');
  valor('aviso',d.alarma?'Alerta activa. Revisa la caja y el sensor.':'');
  valor('ok',d.ok);valor('fallos',d.fallos);valor('reg',d.reg+' min');
  valor('lim',d.lim);
 }catch{borrar('Sin conexión')}
 finally{clearTimeout(timer)}
}
leer();setInterval(leer,5000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden){borrar('Actualizando');leer()}});
</script></html>)HTML";

static esp_err_t pagina(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, PAGINA, sizeof(PAGINA)-1);
}

static esp_err_t estado(httpd_req_t *r) {
  portENTER_CRITICAL(&candado);
  const Lectura a = registro.actual;
  const uint32_t filas = registro.cantidad;
  portEXIT_CRITICAL(&candado);
  char temp[16] = "null", hum[16] = "null", lim[180], json[640];
  if (isfinite(a.t)) snprintf(temp, sizeof temp, "%.1f", a.t);
  if (isfinite(a.h)) snprintf(hum, sizeof hum, "%.1f", a.h);
  if (LIMITES.validos()) {
    snprintf(lim, sizeof lim, "Límites de aire %.1f a %.1f °C y %.1f a %.1f %% HR.",
             LIMITES.tMin, LIMITES.tMax, LIMITES.hMin, LIMITES.hMax);
  } else {
    snprintf(lim, sizeof lim, "%s", LIMITES.vacios()
      ? "Límites desactivados. Solo se avisa de problemas de lectura."
      : "Configuración incompleta. Corrige los límites en el sketch.");
  }
  uint32_t edad = uint32_t(esp_timer_get_time()/1000000ULL) - a.segundo;
  int n = snprintf(json, sizeof json,
    R"JSON({"t":%s,"h":%s,"estado":"%s","codigo":%u,"alarma":%s,"edad":%lu,"ok":%lu,"fallos":%lu,"reg":%lu,"lim":"%s"})JSON",
    temp, hum, texto(a.estado), (unsigned)a.estado, a.alarma ? "true":"false",
    (unsigned long)edad, (unsigned long)a.buenas, (unsigned long)a.malas,
    (unsigned long)filas, lim);
  if (n < 0 || size_t(n) >= sizeof json) return httpd_resp_send_500(r);
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, json, n);
}

// Envía el anillo por bloques. Las lecturas continúan durante la descarga.
static esp_err_t csv(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/csv; charset=utf-8");
  httpd_resp_set_hdr(r, "Content-Disposition", "attachment; filename=caja.csv");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  if (httpd_resp_sendstr_chunk(r,
    "minuto,t_min_C,t_max_C,hr_min_pct,hr_max_pct,validas,fallidas,fuera_de_rango\r\n") != ESP_OK)
    return ESP_FAIL;
  portENTER_CRITICAL(&candado);
  const uint32_t fin = registro.actual.segundo / 60 + 1;
  const uint32_t n = registro.cantidad;
  portEXIT_CRITICAL(&candado);
  char bloque[1024];
  size_t usado = 0;
  for (uint32_t i = fin - n; i < fin; ++i) {
    portENTER_CRITICAL(&candado);
    const Minuto m = registro.datos[i % Registro::CAPACIDAD];
    portEXIT_CRITICAL(&candado);
    if (m.indice != i || (!m.buenas && !m.malas)) continue;
    int bytes = m.csv(bloque + usado, sizeof bloque - usado);
    if (bytes <= 0 || size_t(bytes) >= sizeof bloque - usado) return ESP_FAIL;
    usado += bytes;
    if (usado > sizeof bloque - 100) {
      if (httpd_resp_send_chunk(r, bloque, usado) != ESP_OK) return ESP_FAIL;
      usado = 0;
    }
  }
  if (usado && httpd_resp_send_chunk(r, bloque, usado) != ESP_OK) return ESP_FAIL;
  return httpd_resp_send_chunk(r, nullptr, 0);
}

static bool ruta(const char *uri, esp_err_t (*funcion)(httpd_req_t *)) {
  httpd_uri_t util = {};
  util.uri = uri;
  util.method = HTTP_GET;
  util.handler = funcion;
  return httpd_register_uri_handler(servidor, &util) == ESP_OK;
}

static void mostrarRed() {
  if (!servidor) { Serial.println("Panel no disponible. USB activo."); return; }
  Serial.printf("WiFi: %s | Clave de este arranque: %s\n", NOMBRE_RED, clave);
  Serial.print("Panel: http://");
  Serial.println(WiFi.softAPIP());
}

static void iniciarPanel() {
  if (!WiFi.mode(WIFI_AP)) { mostrarRed(); return; }
  snprintf(clave, sizeof clave, "%08lx%08lx",
           (unsigned long)esp_random(), (unsigned long)esp_random());
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = 7168;
  config.lru_purge_enable = true;
  if (!WiFi.softAP(NOMBRE_RED, clave, 1, 0, 3) ||
      httpd_start(&servidor, &config) != ESP_OK ||
      !ruta("/", pagina) || !ruta("/estado", estado) || !ruta("/registro.csv", csv)) {
    if (servidor) httpd_stop(servidor);
    servidor = nullptr;
    WiFi.mode(WIFI_OFF);
  }
  mostrarRed();
}
