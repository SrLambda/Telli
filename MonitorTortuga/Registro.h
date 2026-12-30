#pragma once
// Esta pestaña contiene la lógica que también se puede probar en un PC.
#include <math.h>
#include <stdint.h>
#include <stdio.h>

struct Limites {
  float tMin, tMax, hMin, hMax;
  bool vacios() const {
    return isnan(tMin) && isnan(tMax) && isnan(hMin) && isnan(hMax);
  }
  bool validos() const {
    return isfinite(tMin) && isfinite(tMax) && isfinite(hMin) &&
           isfinite(hMax) && tMin < tMax && hMin < hMax &&
           hMin >= 0 && hMax <= 100;
  }
};

enum class Estado { INICIO, SIN_LIMITES, NORMAL, FUERA, REINTENTO, FALLO, CONFIG };
inline const char *texto(Estado e) {
  switch (e) {
    case Estado::INICIO:      return "Iniciando";
    case Estado::SIN_LIMITES: return "Sin límites";
    case Estado::NORMAL:      return "En rango";
    case Estado::FUERA:       return "Fuera de rango";
    case Estado::REINTENTO:   return "Revisar lectura";
    case Estado::FALLO:       return "Fallo del sensor";
    default:                  return "Revisar límites";
  }
}

// Un minuto guarda extremos de lecturas válidas, errores y salidas de rango.
// Los tiempos son relativos al arranque. No se necesita reloj ni conexión.
struct Minuto {
  uint32_t indice = 0;
  int16_t tMin = 0, tMax = 0, hMin = 0, hMax = 0;  // Décimas
  uint8_t buenas = 0, malas = 0, fuera = 0;

  void agregar(float t, float h, bool excede) {
    if (!isfinite(t) || !isfinite(h)) { ++malas; return; }
    const int16_t tc = lroundf(t * 10), hr = lroundf(h * 10);
    if (!buenas || tc < tMin) tMin = tc;
    if (!buenas || tc > tMax) tMax = tc;
    if (!buenas || hr < hMin) hMin = hr;
    if (!buenas || hr > hMax) hMax = hr;
    ++buenas;
    if (excede) ++fuera;
  }

  int csv(char *fila, size_t n) const {
    if (!buenas) return snprintf(fila, n, "%lu,,,,,0,%u,0\r\n",
                                 (unsigned long)indice, (unsigned)malas);
    return snprintf(fila, n, "%lu,%.1f,%.1f,%.1f,%.1f,%u,%u,%u\r\n",
        (unsigned long)indice, tMin / 10., tMax / 10., hMin / 10., hMax / 10.,
        (unsigned)buenas, (unsigned)malas, (unsigned)fuera);
  }
};

struct Lectura {
  float t = NAN, h = NAN;
  uint32_t segundo = 0, buenas = 0, malas = 0;
  Estado estado = Estado::INICIO;
  uint8_t seguidas = 0;
  bool alarma = false;
};

struct Registro {
  static constexpr unsigned CAPACIDAD = 1440;
  Lectura actual;
  Minuto datos[CAPACIDAD] = {};
  uint32_t cantidad = 0;

  void tomar(uint32_t segundo, float t, float h, const Limites &lim) {
    Lectura &a = actual;
    a.segundo = segundo;
    const bool ok = isfinite(t) && isfinite(h) && t >= -20 && t <= 60 &&
                    h >= 5 && h <= 95;  // Envolvente DHT11. No es un objetivo clínico.
    const bool excede = ok && lim.validos() &&
        (t < lim.tMin || t > lim.tMax || h < lim.hMin || h > lim.hMax);
    a.t = ok ? t : NAN;
    a.h = ok ? h : NAN; // Nunca mostrar el último dato como si fuera actual.
    if (ok) ++a.buenas; else ++a.malas;
    // Tres fallos o lecturas fuera de rango consecutivas activan el aviso.
    // Un error intercalado no silencia una alarma ya activa.
    if (!ok || excede) {
      if (a.seguidas < 3) ++a.seguidas;
    } else {
      a.seguidas = 0;
    }
    a.alarma = a.seguidas >= 3;
    if (!ok) a.estado = a.alarma ? Estado::FALLO : Estado::REINTENTO;
    else if (lim.vacios()) a.estado = Estado::SIN_LIMITES;
    else if (!lim.validos()) a.estado = Estado::CONFIG;
    else a.estado = excede ? Estado::FUERA : Estado::NORMAL;
    const uint32_t indice = segundo / 60;
    Minuto &m = datos[indice % CAPACIDAD];
    if (!cantidad || m.indice != indice) {
      m = Minuto{};
      m.indice = indice;
      if (cantidad < CAPACIDAD) ++cantidad;
    }
    m.agregar(a.t, a.h, excede);
  }
};

struct Silencio {
  static constexpr uint32_t DURACION = 300000;
  uint32_t inicio = 0;
  bool activo = false;

  void actualizar(uint32_t ahora, bool alarma, bool pulsado) {
    if (!alarma || uint32_t(ahora - inicio) >= DURACION) activo = false;
    if (alarma && pulsado) { inicio = ahora; activo = true; }
  }
};
