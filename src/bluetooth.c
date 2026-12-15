/**
 * @file    bluetooth.c
 * @brief   Recepción por interrupción (INT_RDA), intérprete de órdenes y envío de registros.
 */
#include "bluetooth.h"

#define BT_BUF 32   ///< Longitud máxima de una orden.

/** @name Registros del EUSART (PIC16F887) */
///@{
#byte TXSTA   = 0x98    ///< Control de transmisión.
#byte SPBRG   = 0x99    ///< Generador de baudios, byte bajo.
#byte SPBRGH  = 0x9A    ///< Generador de baudios, byte alto.
#byte BAUDCTL = 0x187   ///< Control del generador de baudios.
#bit  BRGH    = TXSTA.2
#bit  BRG16   = BAUDCTL.3
///@}

static char g_rx[BT_BUF];                  ///< Línea que se está recibiendo.
static unsigned int8 g_rx_len = 0;         ///< Caracteres recibidos en la línea actual.
static char g_cmd[BT_BUF];                 ///< Última orden completa.
static volatile int1 g_cmd_listo = 0;      ///< Hay una orden por procesar.
static int1 g_live = 0;                    ///< Envío periódico activo.

/**
 * @brief ISR de recepción del EUSART.
 *
 * Bandera RCIF (PIR1<5>): se borra sola al leer RCREG con getc(). Solo
 * guarda caracteres; la orden se interpreta en el lazo principal para que la
 * ISR dure unos pocos microsegundos. La copia es manual (no strcpy) para no
 * compartir funciones de biblioteca entre la ISR y el programa principal.
 */
#INT_RDA
void isr_rda(void)
{
   unsigned int8 i;
   char c = getc();

   if (c == '\r' || c == '\n') {
      if (g_rx_len > 0 && !g_cmd_listo) {
         for (i = 0; i < g_rx_len; i++) g_cmd[i] = g_rx[i];
         g_cmd[g_rx_len] = 0;
         g_cmd_listo = 1;
      }
      g_rx_len = 0;
   } else if (g_rx_len < BT_BUF - 1) {
      g_rx[g_rx_len++] = c;
   }
}

/**
 * @brief Fija el baud rate calculado y habilita la interrupción de recepción (RCIE).
 *
 * La directiva \#use rs232 ya configura el EUSART; aquí se escriben de forma
 * explícita los valores del cálculo (BRG16 = 0, BRGH = 1, SPBRG = 51 → 9615
 * baudios, error +0,16 %) para que el registro coincida con la documentación.
 */
void bt_init(void)
{
   BRG16  = 0;
   BRGH   = 1;
   SPBRGH = 0;
   SPBRG  = 51;
   clear_interrupt(INT_RDA);
   enable_interrupts(INT_RDA);
}

/** @brief Indica si el modo de envío periódico (LIVE) está activo. */
int1 bt_live(void)
{
   return g_live;
}

/** @brief Escribe el nombre del estado de humedad por el puerto serie. */
static void bt_estado(estado_h_t e)
{
   switch (e) {
      case H_HUMEDO: printf("HUMEDO");    break;
      case H_OPTIMO: printf("OPTIMO");    break;
      default:       printf("SOBRESECO"); break;
   }
}

/** @brief Envía un registro de medición. */
void bt_enviar_registro(registro_t *r)
{
   float h = r->h_x10 / 10.0;
   printf("REG;LOTE=%lu;H=%4.1f;T=%4.1f;RHO=%lu;EST=", r->lote, h, r->t_x10 / 10.0, r->rho);
   bt_estado(humedad_clasificar(h));
   printf("\r\n");
}

/** @brief Envía las variables en tiempo real (modo LIVE, una vez por segundo). */
void bt_enviar_vivo(float t, float m, float h, int1 cargada)
{
   printf("LIVE;T=%4.1f;M=%5.1f", t, m);
   if (cargada) printf(";H=%4.1f", h);
   printf("\r\n");
}

/**
 * @brief Separa la orden en campos por comas.
 * @return Número de campos encontrados (máximo 5).
 */
static unsigned int8 bt_campos(char *s, char **campos)
{
   unsigned int8 n = 0;
   campos[n++] = s;
   while (*s && n < 5) {
      if (*s == ',') {
         *s = 0;
         campos[n++] = s + 1;
      }
      s++;
   }
   return n;
}

/**
 * @brief Interpreta la orden recibida, si hay una. Se llama desde el lazo principal.
 */
void bt_procesar(void)
{
   char *c[5];
   unsigned int8 n;
   unsigned int8 i;
   int1 ok = 0;
   float v1, v2;
   registro_t r;

   if (!g_cmd_listo) return;
   n = bt_campos(g_cmd, c);

   if (strcmp(c[0], "?") == 0) {
      printf("EST;T=%4.1f;M=%5.1f;BAT=%u;HMIN=%4.1f;HMAX=%4.1f;TMAX=%4.1f;LOTE=%lu\r\n",
             sensores_temperatura_c(), sensores_masa_g(), sensores_bateria_pct(),
             g_cfg.hmin, g_cfg.hmax, g_cfg.tmax, g_cfg.lote);
      ok = 1;
   } else if (strcmp(c[0], "SP") == 0 && n == 3) {
      v1 = atof(c[1]);
      v2 = atof(c[2]);
      if (v1 >= 5.0 && v2 <= 25.0 && v1 < v2) {
         g_cfg.hmin = v1;
         g_cfg.hmax = v2;
         cfg_guardar();
         ok = 1;
      }
   } else if (strcmp(c[0], "TMAX") == 0 && n == 2) {
      v1 = atof(c[1]);
      if (v1 >= 20.0 && v1 <= 45.0) { g_cfg.tmax = v1; cfg_guardar(); ok = 1; }
   } else if (strcmp(c[0], "LOTE") == 0 && n == 2) {
      g_cfg.lote = atol(c[1]);
      cfg_guardar();
      ok = 1;
   } else if (strcmp(c[0], "CAL") == 0 && n == 5) {
      for (i = 0; i < 4; i++) g_cfg.a[i] = atof(c[i + 1]);
      cfg_guardar();
      ok = 1;
   } else if (strcmp(c[0], "TOFF") == 0 && n == 2) {
      g_cfg.offset_temp = atof(c[1]);
      sensores_set_offset_temp(g_cfg.offset_temp);
      cfg_guardar();
      ok = 1;
   } else if (strcmp(c[0], "LIVE") == 0 && n == 2) {
      g_live = (c[1][0] == '1');
      ok = 1;
   } else if (strcmp(c[0], "LOG") == 0) {
      for (i = 0; i < NUM_REGISTROS; i++) {
         if (registro_leer(i, &r)) bt_enviar_registro(&r);
      }
      ok = 1;
   }

   if (ok) printf("OK\r\n");
   else    printf("ERR\r\n");
   g_cmd_listo = 0;
}
