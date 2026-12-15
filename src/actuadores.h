/**
 * @file    actuadores.h
 * @brief   Semáforo de LEDs y buzzer que indican el estado de la humedad.
 *
 * | Estado      | LED      | Buzzer al terminar la medición |
 * |-------------|----------|--------------------------------|
 * | SOBRESECO   | Amarillo | 2 pitidos cortos               |
 * | ÓPTIMO      | Verde    | 1 pitido                       |
 * | HÚMEDO      | Rojo     | 3 pitidos cortos               |
 */
#ifndef ACTUADORES_H
#define ACTUADORES_H

void actuadores_init(void);
void semaforo(estado_h_t e);
void semaforo_apagar(void);
void buzzer_pitidos(unsigned int8 n, unsigned int16 ms);

#endif
