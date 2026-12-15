/**
 * @file    teclado.h
 * @brief   Teclado matricial 4x4 en PORTB con interrupción por cambio de estado.
 *
 * Conexión: columnas en RB0-RB3 (salidas), filas en RB4-RB7 (entradas con
 * pull-up interno). En reposo las columnas están en 0: al presionar una tecla
 * su fila baja a 0, cambia RB4-RB7 y se dispara INT_RB (bandera RBIF, INTCON<0>).
 *
 * Distribución de teclas:
 * @verbatim
 *   1  2  3  A      A = número de lote
 *   4  5  6  B      B = reenviar el último registro por Bluetooth
 *   7  8  9  C      C = tara (en edición: punto decimal)
 *   *  0  #  D      D = set points, * = borrar/cancelar, # = medir/aceptar
 * @endverbatim
 */
#ifndef TECLADO_H
#define TECLADO_H

void teclado_init(void);
char teclado_leer(void);

#endif
