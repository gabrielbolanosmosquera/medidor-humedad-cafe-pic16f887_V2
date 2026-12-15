/**
 * @file    actuadores.c
 * @brief   Control de los LEDs del semáforo y del buzzer.
 */
#include "actuadores.h"

/** @brief Apaga LEDs y buzzer al arrancar. */
void actuadores_init(void)
{
   semaforo_apagar();
   output_low(PIN_BUZZER);
}

/** @brief Enciende solo el LED que corresponde al estado de la humedad. */
void semaforo(estado_h_t e)
{
   output_bit(PIN_LED_AMARILLO, e == H_SOBRESECO);
   output_bit(PIN_LED_VERDE,    e == H_OPTIMO);
   output_bit(PIN_LED_ROJO,     e == H_HUMEDO);
}

/** @brief Apaga los tres LEDs. */
void semaforo_apagar(void)
{
   output_low(PIN_LED_ROJO);
   output_low(PIN_LED_AMARILLO);
   output_low(PIN_LED_VERDE);
}

/**
 * @brief Emite n pitidos de la duración indicada.
 * @param n  Número de pitidos.
 * @param ms Duración de cada pitido y de cada pausa (ms).
 */
void buzzer_pitidos(unsigned int8 n, unsigned int16 ms)
{
   while (n--) {
      output_high(PIN_BUZZER);
      delay_ms(ms);
      output_low(PIN_BUZZER);
      delay_ms(ms);
   }
}
