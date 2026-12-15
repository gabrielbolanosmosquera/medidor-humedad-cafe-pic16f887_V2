/**
 * @file    teclado.c
 * @brief   Implementación del teclado 4x4 con INT_RB, antirrebote y barrido.
 */
#include "teclado.h"

/** Registro IOCB (banco 1, 0x96): habilita la interrupción por cambio en cada pin de PORTB. */
#byte IOCB = 0x96

/** Mapa de teclas [fila][columna]. */
static const char g_mapa[4][4] = {
   {'1', '2', '3', 'A'},
   {'4', '5', '6', 'B'},
   {'7', '8', '9', 'C'},
   {'*', '0', '#', 'D'}
};

/** La pone la ISR cuando una fila baja a 0. */
static volatile int1 g_tecla_pendiente = 0;

/**
 * @brief ISR de cambio en PORTB (RB4-RB7).
 *
 * Leer PORTB termina la condición de desajuste (mismatch); si no se lee, la
 * bandera RBIF se volvería a activar apenas se borre. Aquí solo se marca la
 * tecla: el barrido y el antirrebote se hacen fuera de la ISR para no
 * bloquear el muestreo del Timer1.
 */
#INT_RB
void isr_teclado(void)
{
   unsigned int8 v = input_b();          // Lee el puerto: borra el mismatch.
   if ((v & 0xF0) != 0xF0) g_tecla_pendiente = 1;
}

/**
 * @brief Configura PORTB: columnas como salida en 0, filas como entrada con pull-up.
 */
void teclado_init(void)
{
   set_tris_b(0xF0);
   port_b_pullups(0xF0);
   output_b(0x00);
   IOCB = 0xF0;                          // Interrupción solo en RB4-RB7.
   delay_us(10);
   input_b();
   clear_interrupt(INT_RB);
   enable_interrupts(INT_RB);
}

/**
 * @brief Devuelve la tecla presionada, o 0 si no hay ninguna.
 *
 * Deshabilita INT_RB mientras barre las columnas (el barrido cambia el puerto
 * y dispararía interrupciones falsas), espera 20 ms de antirrebote y espera a
 * que se suelte la tecla (máximo 1 s).
 */
char teclado_leer(void)
{
   unsigned int8 col;
   unsigned int8 fila;
   unsigned int8 filas;
   unsigned int8 espera;
   char tecla = 0;

   if (!g_tecla_pendiente) return 0;

   disable_interrupts(INT_RB);
   delay_ms(20);                                   // Antirrebote.

   for (col = 0; col < 4 && tecla == 0; col++) {
      output_b(~(1 << col) & 0x0F);                // Solo la columna 'col' en 0.
      delay_us(10);
      filas = input_b() >> 4;
      for (fila = 0; fila < 4; fila++) {
         if (!bit_test(filas, fila)) {
            tecla = g_mapa[fila][col];
            break;
         }
      }
   }

   output_b(0x00);
   for (espera = 0; espera < 100; espera++) {      // Espera a que se suelte.
      delay_ms(10);
      if ((input_b() & 0xF0) == 0xF0) break;
   }
   delay_ms(20);
   input_b();
   clear_interrupt(INT_RB);
   g_tecla_pendiente = 0;
   enable_interrupts(INT_RB);
   return tecla;
}
