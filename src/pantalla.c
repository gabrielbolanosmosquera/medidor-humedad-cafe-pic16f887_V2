/**
 * @file    pantalla.c
 * @brief   Implementación de las pantallas de la LCD.
 */
#include "pantalla.h"

/** @brief Inicializa la LCD y muestra la pantalla de bienvenida. */
void pantalla_init(void)
{
   lcd_init();
   pantalla_mensaje("MEDIDOR HUMEDAD ", "CAFE PERGAMINO  ");
}

/** @brief Escribe el nombre del estado de humedad (9 caracteres). */
static void pantalla_estado(estado_h_t e)
{
   switch (e) {
      case H_HUMEDO:    printf(lcd_putc, "HUMEDO   "); break;
      case H_OPTIMO:    printf(lcd_putc, "OPTIMO   "); break;
      default:          printf(lcd_putc, "SOBRESECO"); break;
   }
}

/**
 * @brief Escribe una cadena y la completa con espacios hasta 'ancho' caracteres.
 */
static void pantalla_texto(char *s, unsigned int8 ancho)
{
   unsigned int8 n = 0;
   while (*s && n < ancho) {
      lcd_putc(*s++);
      n++;
   }
   while (n++ < ancho) lcd_putc(' ');
}

/** @brief Muestra un mensaje de dos líneas. */
void pantalla_mensaje(char *l1, char *l2)
{
   lcd_gotoxy(1, 1);
   pantalla_texto(l1, 16);
   lcd_gotoxy(1, 2);
   pantalla_texto(l2, 16);
}

/**
 * @brief Pantalla principal, actualizada cada 250 ms.
 * @verbatim
 *  T:24.1C M:105.2g      T:24.1C M:  0.0g
 *  H:11.4% OPTIMO        Bat: 87% #Medir
 *  (celda con grano)     (celda vacía)
 * @endverbatim
 */
void pantalla_menu(float t, float m, int1 cargada, float h, estado_h_t e, unsigned int8 bat)
{
   lcd_gotoxy(1, 1);
   printf(lcd_putc, "T:%4.1fC M:%5.1fg", t, m);
   lcd_gotoxy(1, 2);
   if (cargada) {
      printf(lcd_putc, "H:%4.1f%% ", h);
      pantalla_estado(e);
   } else {
      printf(lcd_putc, "Bat:%3u%% #Medir ", bat);
   }
}

/**
 * @brief Resultado de la medición.
 * @verbatim
 *  L0012  H:11.4%
 *  OPTIMO   T:24.1
 * @endverbatim
 */
void pantalla_resultado(unsigned int16 lote, float h, estado_h_t e, float t)
{
   lcd_gotoxy(1, 1);
   printf(lcd_putc, "L%04lu  H:%4.1f%% ", lote, h);
   lcd_gotoxy(1, 2);
   pantalla_estado(e);
   printf(lcd_putc, "T:%4.1f", t);
}

/** @brief Pantalla de ingreso de un número (set point o lote). */
void pantalla_edicion(char *titulo, char *buf)
{
   lcd_gotoxy(1, 1);
   pantalla_texto(titulo, 16);
   lcd_gotoxy(1, 2);
   lcd_putc('>');
   pantalla_texto(buf, 6);
   printf(lcd_putc, " *Bor #OK");
}

/** @brief Muestra la temperatura mientras se espera que se estabilice. */
void pantalla_estabilizando(float t)
{
   lcd_gotoxy(1, 1);
   printf(lcd_putc, "ESTABILIZANDO...");
   lcd_gotoxy(1, 2);
   printf(lcd_putc, "T:%4.1fC  *Salir", t);
}
