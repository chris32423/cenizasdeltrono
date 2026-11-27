WAR OF THE KNIGHTS - PORT INICIAL PARA PSP

Este paquete es un port nativo inicial para PSP basado en el concepto del HTML original.
No es el HTML ejecutándose en el navegador de PSP: está reescrito en C para PSPSDK.

Incluye:
- Arena de batalla y zonas de captura representadas en pantalla.
- Movimiento con stick analógico y cruceta.
- Enemigos que persiguen al jugador.
- Combate cuerpo a cuerpo, espada y mandoble simplificados.
- Vida, bajas, esquiva y carrera.
- Controles físicos de PSP.

CONTROLES
- Stick analógico / cruceta: mover
- X: atacar
- O: esquivar
- R: correr
- Triángulo: mandoble
- Cuadrado: espada
- START: menú / comenzar
- SELECT: pausa (desde partida)

COMPILAR
1. Instala PSPSDK en un entorno compatible.
2. Abre una terminal en esta carpeta.
3. Ejecuta: make
4. El resultado esperado es EBOOT.PBP.

IMPORTANTE
Este es un primer port jugable de base, no una conversión completa de todas las funciones
del HTML. El original usa Three.js/WebGL y sistemas complejos (caballo, arco, magos,
arpón, mapas y captura avanzada); esos sistemas necesitan una segunda fase de portado
y optimización para el hardware PSP. El EBOOT.PBP no se incluye porque requiere compilar
con PSPSDK.
