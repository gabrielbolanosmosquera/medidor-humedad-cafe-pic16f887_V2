/**
 * @file    pantalla.h
 * @brief   Pantallas de la LCD 16x2 (librería lcd.c de CCS, bus de 4 bits en PORTD).
 *
 * Todas las líneas se escriben completas (16 caracteres) para no dejar restos
 * de la pantalla anterior sin tener que borrar la LCD, lo que causaría parpadeo.
 */
#ifndef PANTALLA_H
#define PANTALLA_H

void pantalla_init(void);
void pantalla_mensaje(char *l1, char *l2);
void pantalla_menu(float t, float m, int1 cargada, float h, estado_h_t e, unsigned int8 bat);
void pantalla_resultado(unsigned int16 lote, float h, estado_h_t e, float t);
void pantalla_edicion(char *titulo, char *buf);
void pantalla_estabilizando(float t);

#endif
