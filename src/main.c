/**
 * @file    main.c
 * @brief   Programa principal del medidor portátil de humedad para café pergamino seco.
 *
 * Proyecto final de Microcontroladores, Universidad del Cauca, 2026-2.
 * Compilador: CCS C (PCM) para PIC16F887 con oscilador interno de 8 MHz.
 *
 * @note Estado: proyecto diseñado, sin montaje. El firmware se verifica en
 *       simulación (Proteus); el montaje, la caracterización experimental y la
 *       calibración siguen el plan de implementación del reporte técnico. Los
 *       coeficientes del modelo de humedad son provisionales.
 *
 * Organización: cada módulo tiene un .h con su interfaz documentada y un .c
 * con la implementación. Como CCS compila una sola unidad, main.c incluye los
 * .c en orden de dependencias.
 *
 * @author Gabriel Fernando Mosquera
 * @date   2026
 */
#include "config.h"
#include <lcd.c>

#priority INT_RDA, INT_TIMER1, INT_RB   ///< Orden de atención si hay varias banderas activas.

#include "almacenamiento.c"
#include "humedad.c"
#include "sensores.c"
#include "actuadores.c"
#include "pwm.c"
#include "pantalla.c"
#include "teclado.c"
#include "bluetooth.c"
#include "fsm.c"

/**
 * @brief Inicializa los módulos y ejecuta el lazo principal.
 *
 * Orden de arranque: actuadores apagados, configuración desde la EEPROM,
 * LCD, PWM, ADC y Timer1, teclado, EUSART; luego se habilitan las
 * interrupciones globales (GIE y PEIE), se espera 0,5 s para llenar los
 * filtros y se toma la tara con la celda vacía.
 */
void main(void)
{
   setup_oscillator(OSC_8MHZ);
   actuadores_init();
   cfg_cargar();
   sensores_set_offset_temp(g_cfg.offset_temp);
   pantalla_init();
   pwm_init();
   sensores_init();
   teclado_init();
   bt_init();
   enable_interrupts(GLOBAL);

   delay_ms(500);             // 50 ticks: los filtros de 16 muestras quedan llenos.
   sensores_tarar();
   buzzer_pitidos(1, 80);
   fsm_init();

   while (TRUE) {
      fsm_ejecutar();
      bt_procesar();
   }
}
