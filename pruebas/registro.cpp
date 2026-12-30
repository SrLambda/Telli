// Pruebas sin hardware. Los intervalos son ficticios y solo sirven para probar lógica.
#include "../MonitorTortuga/Registro.h"
#include <cassert>
#include <cstring>
int main() {
  Registro r;
  const Limites sin{NAN,NAN,NAN,NAN}, sim{10,15,20,30}, mal{15,10,NAN,NAN};
  assert(sin.vacios() && !sin.validos() && !mal.vacios() && !mal.validos());
  r.tomar(5,10,20,sin);
  assert(r.actual.estado == Estado::SIN_LIMITES && !r.actual.alarma);
  r.tomar(10,10,20,mal);
  assert(r.actual.estado == Estado::CONFIG);
  r.tomar(15,15,30,sim);
  assert(r.actual.estado == Estado::NORMAL);
  r.tomar(20,10,20,sim);
  assert(r.actual.estado == Estado::NORMAL);
  r.tomar(25,16,30,sim);
  assert(r.actual.estado == Estado::FUERA && !r.actual.alarma);
  r.tomar(30,15,18,sim);
  assert(!r.actual.alarma);
  r.tomar(35,16,30,sim);
  assert(r.actual.alarma);
  r.tomar(40,NAN,22,sim);
  assert(r.actual.alarma && isnan(r.actual.t) && isnan(r.actual.h));
  r.tomar(45,12,25,sim);
  assert(!r.actual.alarma && r.actual.estado == Estado::NORMAL);
  char fila[128];
  r.datos[0].csv(fila, sizeof fila);
  assert(!strcmp(fila, "0,10.0,16.0,18.0,30.0,8,1,3\r\n"));
  r.tomar(60,NAN,NAN,sin);
  assert(r.actual.estado == Estado::REINTENTO && !r.actual.alarma);
  r.tomar(65,15,INFINITY,sin);
  r.tomar(70,0,0,sin);
  assert(r.actual.estado == Estado::FALLO && r.actual.alarma);
  r.datos[1].csv(fila,sizeof fila);
  assert(!strcmp(fila,"1,,,,,0,3,0\r\n"));
  r.tomar(120,13,24,sin);
  assert(!r.actual.alarma && r.actual.estado == Estado::SIN_LIMITES);
  Silencio s;
  const uint32_t inicio = 0xfffffff0u;
  s.actualizar(inicio,true,true);
  s.actualizar(inicio+299999u,true,false);
  assert(s.activo);
  s.actualizar(inicio+300000u,true,false);
  assert(!s.activo);
  s.actualizar(330000,true,true);
  s.actualizar(330005,false,false);
  assert(!s.activo);
  Registro dia;
  for(unsigned i=0;i<25u*3600;i+=5) dia.tomar(i, 13, 29, sim);
  assert(dia.cantidad==1440 && dia.actual.buenas==18000);
  for(unsigned i=60;i<1500;++i) {
    const Minuto &m=dia.datos[i%1440];
    assert(m.indice==i && m.buenas==12 && m.fuera==0 && m.malas==0);
  }
  puts("OK. Límites, fallos, recuperación, CSV, silencio y 25 horas simuladas.");
}
