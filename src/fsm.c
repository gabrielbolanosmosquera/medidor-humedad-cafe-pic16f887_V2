/**
 * @file    fsm.c
 * @brief   Implementación de la máquina de estados.
 *
 * fsm_ejecutar() se llama sin cesar desde el lazo principal y nunca se queda
 * esperando: cada estado revisa su condición y retorna. Los tiempos se miden
 * con los ticks de 10 ms del Timer1; la resta de enteros sin signo funciona
 * aunque el contador dé la vuelta.
 */
#include "fsm.h"

static estado_t  g_estado = EST_MENU;      ///< Estado actual.
static int1      g_entrada = 1;            ///< 1 la primera vez que se ejecuta un estado.
static unsigned int16 g_t_estado;          ///< Tick en que se entró al estado.
static unsigned int16 g_t_tecla;           ///< Tick de la última tecla (inactividad).
static unsigned int16 g_t_refresco;        ///< Tick del último refresco de la LCD.
static unsigned int16 g_t_live;            ///< Tick del último envío LIVE.
static edicion_t g_edicion;                ///< Valor en edición.
static char      g_buf[7];                 ///< Texto que se está escribiendo.
static unsigned int8 g_buf_len;            ///< Caracteres en g_buf.

/** @brief Cambia de estado y marca la entrada para dibujar la pantalla una vez. */
static void ir_a(estado_t e)
{
   g_estado = e;
   g_entrada = 1;
   g_t_estado = tiempo_ticks();
}

/** @brief Muestra un error, pita 1 s y pasa a EST_ERROR. */
static void mostrar_error(char *l1, char *l2)
{
   pantalla_mensaje(l1, l2);
   semaforo_apagar();
   buzzer_pitidos(1, 1000);
   ir_a(EST_ERROR);
   g_entrada = 0;
}

/** @brief Ticks transcurridos desde t0. */
static unsigned int16 desde(unsigned int16 t0)
{
   return tiempo_ticks() - t0;
}

/** @brief Prepara la edición de un valor numérico. */
static void editar(edicion_t que)
{
   g_edicion = que;
   g_buf_len = 0;
   g_buf[0] = 0;
   ir_a(EST_EDITAR);
}

/** @brief Valida y guarda el valor escrito. @return 1 si se aceptó. */
static int1 guardar_edicion(void)
{
   float v = atof(g_buf);

   switch (g_edicion) {
      case EDIT_LOTE:
         if (v < 1.0 || v > 9999.0) return 0;
         g_cfg.lote = (unsigned int16)v;
         break;
      case EDIT_HMIN:
         if (v < 5.0 || v >= g_cfg.hmax) return 0;
         g_cfg.hmin = v;
         break;
      case EDIT_HMAX:
         if (v > 25.0 || v <= g_cfg.hmin) return 0;
         g_cfg.hmax = v;
         break;
      case EDIT_TMAX:
         if (v < 20.0 || v > 45.0) return 0;
         g_cfg.tmax = v;
         break;
   }
   cfg_guardar();
   return 1;
}

/** @brief Inicia la máquina en EST_MENU. */
void fsm_init(void)
{
   g_t_tecla = tiempo_ticks();
   g_t_refresco = g_t_tecla;
   g_t_live = g_t_tecla;
   ir_a(EST_MENU);
}

/**
 * @brief Ejecuta un paso de la máquina de estados.
 */
void fsm_ejecutar(void)
{
   char  k = teclado_leer();
   float t, m, rho, h, vc;
   int1  cargada;
   estado_h_t e;
   registro_t r;

   if (k != 0) g_t_tecla = tiempo_ticks();

   switch (g_estado) {

   // ------------------------------------------------------------------
   case EST_MENU:
      if (g_entrada || desde(g_t_refresco) >= TICKS_REFRESCO) {
         g_entrada = 0;
         g_t_refresco = tiempo_ticks();
         t = sensores_temperatura_c();
         m = sensores_masa_g();
         cargada = (m >= MASA_MIN_G);
         h = humedad_calcular(sensores_vcap_v(), humedad_densidad(m), t);
         e = humedad_clasificar(h);
         pantalla_menu(t, m, cargada, h, e, sensores_bateria_pct());
         if (cargada) semaforo(e);          // El actuador sigue los set points en vivo.
         else         semaforo_apagar();
         if (bt_live() && desde(g_t_live) >= TICKS_POR_SEG) {
            g_t_live = tiempo_ticks();
            bt_enviar_vivo(t, m, h, cargada);
         }
      }
      if (k == '#')      ir_a(EST_VERIFICAR);
      else if (k == 'A') editar(EDIT_LOTE);
      else if (k == 'B') {
         if (registro_leer(0, &r)) bt_enviar_registro(&r);
         pantalla_mensaje("REGISTRO", "ENVIADO");
         delay_ms(800);
         g_entrada = 1;
      }
      else if (k == 'C') {
         sensores_tarar();
         pantalla_mensaje("TARA LISTA", "CELDA VACIA = 0g");
         buzzer_pitidos(1, 100);
         delay_ms(800);
         g_entrada = 1;
      }
      else if (k == 'D') ir_a(EST_CONFIG);
      else if (desde(g_t_tecla) >= TICKS_REPOSO && !bt_live()) ir_a(EST_REPOSO);
      break;

   // ------------------------------------------------------------------
   case EST_CONFIG:
      if (g_entrada) {
         g_entrada = 0;
         pantalla_mensaje("1:Hmin  2:Hmax", "3:Tmax  *:Salir");
      }
      if (k == '1')      editar(EDIT_HMIN);
      else if (k == '2') editar(EDIT_HMAX);
      else if (k == '3') editar(EDIT_TMAX);
      else if (k == '*') ir_a(EST_MENU);
      break;

   // ------------------------------------------------------------------
   case EST_EDITAR:
      if (k >= '0' && k <= '9' && g_buf_len < 5) {
         g_buf[g_buf_len++] = k;
         g_buf[g_buf_len] = 0;
         g_entrada = 1;
      } else if (k == 'C' && g_edicion != EDIT_LOTE && strchr(g_buf, '.') == 0 && g_buf_len < 5) {
         g_buf[g_buf_len++] = '.';          // En edición, C es el punto decimal.
         g_buf[g_buf_len] = 0;
         g_entrada = 1;
      } else if (k == '*') {
         if (g_buf_len == 0) { ir_a(EST_MENU); break; }
         g_buf[--g_buf_len] = 0;
         g_entrada = 1;
      } else if (k == '#' && g_buf_len > 0) {
         if (guardar_edicion()) {
            pantalla_mensaje("GUARDADO", "");
            buzzer_pitidos(1, 100);
            delay_ms(700);
            ir_a(EST_MENU);
         } else {
            pantalla_mensaje("FUERA DE RANGO", "");
            buzzer_pitidos(2, 150);
            delay_ms(700);
            g_buf_len = 0;
            g_buf[0] = 0;
            g_entrada = 1;
         }
         break;
      }
      if (g_entrada) {
         g_entrada = 0;
         switch (g_edicion) {
            case EDIT_LOTE: pantalla_edicion("LOTE (1-9999)", g_buf);  break;
            case EDIT_HMIN: pantalla_edicion("H MINIMA (%)", g_buf);   break;
            case EDIT_HMAX: pantalla_edicion("H MAXIMA (%)", g_buf);   break;
            case EDIT_TMAX: pantalla_edicion("T MAXIMA (C)", g_buf);   break;
         }
      }
      break;

   // ------------------------------------------------------------------
   case EST_VERIFICAR:
      if (k == '*') { ir_a(EST_MENU); break; }
      m = sensores_masa_g();
      t = sensores_temperatura_c();
      if (m < MASA_MIN_G)                          { mostrar_error("CELDA VACIA", "LLENE Y ENRASE"); break; }
      if (!humedad_densidad_valida(humedad_densidad(m))) { mostrar_error("LLENADO INCORR.", "REVISE LA CELDA"); break; }
      if (t > g_cfg.tmax)                          { mostrar_error("MUESTRA CALIENTE", "ESPERE 30 MIN"); break; }
      if (sensores_temp_estable()) {
         sensores_medicion_iniciar();
         ir_a(EST_MIDIENDO);
      } else if (desde(g_t_estado) >= TICKS_ESTABILIZAR) {
         mostrar_error("TEMP. INESTABLE", "REVISE EL LM35");
      } else if (g_entrada || desde(g_t_refresco) >= TICKS_REFRESCO) {
         g_entrada = 0;
         g_t_refresco = tiempo_ticks();
         pantalla_estabilizando(t);
      }
      break;

   // ------------------------------------------------------------------
   case EST_MIDIENDO:
      if (g_entrada) {
         g_entrada = 0;
         pantalla_mensaje("MIDIENDO...", "NO MUEVA EQUIPO");
      }
      if (sensores_medicion_lista()) {
         vc  = sensores_medicion_volt(CANAL_CAPACITIVO);
         t   = sensores_temp_desde_volt(sensores_medicion_volt(CANAL_TEMPERATURA));
         m   = sensores_masa_desde_volt(sensores_medicion_volt(CANAL_MASA));
         rho = humedad_densidad(m);
         h   = humedad_calcular(vc, rho, t);
         e   = humedad_clasificar(h);

         semaforo(e);
         pantalla_resultado(g_cfg.lote, h, e, t);
         r.lote  = g_cfg.lote;
         r.h_x10 = (unsigned int16)(h * 10.0 + 0.5);
         r.t_x10 = (unsigned int16)(t * 10.0 + 0.5);
         r.rho   = (unsigned int16)(rho + 0.5);
         registro_guardar(&r);
         bt_enviar_registro(&r);
         buzzer_pitidos(e == H_OPTIMO ? 1 : (e == H_SOBRESECO ? 2 : 3), 120);
         ir_a(EST_RESULTADO);
         g_entrada = 0;
      }
      break;

   // ------------------------------------------------------------------
   case EST_RESULTADO:
      if (k != 0 || desde(g_t_estado) >= TICKS_RESULTADO) ir_a(EST_MENU);
      break;

   // ------------------------------------------------------------------
   case EST_ERROR:
      if (k != 0 || desde(g_t_estado) >= 5 * TICKS_POR_SEG) ir_a(EST_MENU);
      break;

   // ------------------------------------------------------------------
   case EST_REPOSO:
      pantalla_mensaje("REPOSO", "PULSE UNA TECLA");
      pwm_brillo(0);
      semaforo_apagar();
      sleep();                 // Timer1 y Timer2 se detienen; INT_RB lo despierta.
      delay_cycles(1);
      teclado_leer();          // La tecla que despertó al equipo no ejecuta acciones.
      pwm_brillo(BRILLO_NORMAL);
      g_t_tecla = tiempo_ticks();
      ir_a(EST_MENU);
      break;
   }
}
