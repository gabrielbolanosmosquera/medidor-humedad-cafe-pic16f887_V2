# Medidor portátil de humedad para café pergamino seco (PIC16F887)

Proyecto final de **Microcontroladores**, Universidad del Cauca, periodo 2026-2.
Estudiante: Gabriel Fernando Mosquera. Profesor: Ing. Fernando Aparicio Urbano Molano.

Equipo de mano que mide la humedad de una muestra de café pergamino seco con una celda capacitiva, corrige la lectura con la densidad aparente (celda de carga) y la temperatura (LM35), la compara con set points ingresados por teclado, enciende un semáforo de LEDs y envía cada medición por Bluetooth.

> **Estado:** diseñado y verificado por simulación (ngspice y banco de pruebas del firmware). No se ha montado ni compilado en CCS. Los coeficientes de humedad son provisionales hasta la calibración.

El reporte técnico completo está en [`docs/Reporte_Tecnico_Medidor_Humedad_Cafe_PIC16F887.pdf`](docs/Reporte_Tecnico_Medidor_Humedad_Cafe_PIC16F887.pdf).

## Contenido

| Carpeta / archivo | Contenido |
|---|---|
| `src/` | Firmware en CCS C: `main.c`, `config.h` y 10 módulos (`.h` interfaz, `.c` implementación) |
| `docs/`, `Doxyfile` | Página principal de Doxygen y reporte técnico en PDF |
| `pruebas/` | Banco de pruebas en PC: ejecuta el firmware real con periféricos simulados (23 pruebas) |
| `caracterizacion/` | Circuitos ngspice (`.cir`), resultados y script de gráficas |
| `esquemas/` | Hojas del circuito esquemático (PNG) y los scripts que las generan |

## Hardware en resumen

| Bloque | Conexión |
|---|---|
| PIC16F887 | Oscilador interno 8 MHz; CONFIG1 = 0x23E4, CONFIG2 = 0x3FFF |
| Celda capacitiva | Excitación CCP1/RC2 (100 kHz, 50 %); salida acondicionada en AN0 |
| LM35 | Ganancia 9,2 + RC 15,9 Hz → AN1 |
| Celda de carga | INA125P, G = 1542 → AN2 |
| Batería | Divisor 100 k / 47 k → AN3 |
| LCD 16×2 | RD0 (E), RD1 (RS), RD2 (RW), RD4–RD7 (D4–D7); retroiluminación por CCP2/RC1 |
| Teclado 4×4 | Columnas RB0–RB3, filas RB4–RB7 (pull-up + interrupción por cambio) |
| Semáforo / buzzer | RE0 rojo, RE1 amarillo, RE2 verde; buzzer RC0 |
| HC-05 | RC6/TX (divisor 1 k / 2 k) y RC7/RX, 9600 8N1 |

## Compilar y programar

1. Abrir `src/main.c` en CCS C (PCM) y compilar para el PIC16F887; los demás `.c` se incluyen desde `main.c`.
2. Programar `main.hex` por ICSP (MCLR, VDD, VSS, PGD/RB7, PGC/RB6) sin pulsar teclas durante la programación.

## Documentación

```
doxygen Doxyfile
```
Abrir `docs_html/html/index.html`.

## Banco de pruebas

```
cd pruebas
python3 generar.py fw_gen.c
gcc -std=gnu99 -O1 -o pruebas pruebas.c -lm
./pruebas
```
Resultado esperado: `TOTAL|23 de 23`.

## Órdenes por Bluetooth

| Orden | Acción |
|---|---|
| `?` | Estado y set points |
| `SP,hmin,hmax` | Set points de humedad |
| `TMAX,t` | Temperatura máxima de la muestra |
| `LOTE,n` | Número de lote |
| `CAL,a0,a1,a2,a3` | Coeficientes de calibración |
| `TOFF,x` | Corrección de un punto del LM35 |
| `LIVE,1` / `LIVE,0` | Envío de datos cada segundo |
| `LOG` | Últimos 16 registros |
