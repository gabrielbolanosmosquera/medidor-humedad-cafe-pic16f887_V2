/**
 * @file    sensores.c
 * @brief   Implementación de la adquisición, el filtro de promedio móvil y la
 *          conversión a unidades físicas.
 */
#include "sensores.h"

/**
 * Filtros de promedio móvil, uno por canal. Son cuatro variables separadas
 * (37 bytes cada una) y no un arreglo de 148 bytes, para que cada una quepa
 * en un banco de RAM del PIC16.
 */
static filtro_t g_f_cap, g_f_temp, g_f_masa, g_f_bat;

/** @brief Devuelve el filtro del canal indicado. */
static filtro_t *filtro(unsigned int8 canal)
{
   switch (canal) {
      case CANAL_CAPACITIVO:  return &g_f_cap;
      case CANAL_TEMPERATURA: return &g_f_temp;
      case CANAL_MASA:        return &g_f_masa;
      default:                return &g_f_bat;
   }
}

/** Contador de ticks de 10 ms desde el arranque (lo escribe la ISR). */
static volatile unsigned int16 g_ticks = 0;

/** Cuentas del ADC de la masa con la celda vacía (tara). */
static unsigned int16 g_tara = 0;

/** Corrección de un punto del LM35 en °C (calibración contra un termómetro). */
static float g_offset_temp = 0.0;

/** Promedios de temperatura tomados una vez por segundo, para la estabilidad. */
static unsigned int16 g_hist_temp[ESTABILIDAD_VENTANA];
static unsigned int8  g_hist_idx = 0;
static unsigned int8  g_hist_llenas = 0;
static unsigned int8  g_div_seg = 0;

/** Acumuladores del promedio de MUESTRAS_MEDICION muestras al medir. */
static unsigned int32 g_acum[NUM_CANALES];
static volatile unsigned int8 g_muestras_medicion = 0;
static volatile int1 g_midiendo = 0;

/**
 * @brief Agrega una muestra al filtro y aplica el rechazo de picos.
 *
 * @param f       Filtro del canal.
 * @param x       Lectura cruda del ADC (0 a 1023).
 * @param umbral  Distancia máxima al promedio, en cuentas. 0 desactiva el rechazo.
 * @return        La muestra que entró al filtro (la cruda, o el promedio si se rechazó).
 */
static unsigned int16 filtro_agregar(filtro_t *f, unsigned int16 x, unsigned int16 umbral)
{
   unsigned int16 prom;
   unsigned int16 dif;

   if (umbral != 0 && f->llenas == FILTRO_N) {
      prom = f->suma >> FILTRO_SHIFT;
      dif  = (x > prom) ? (x - prom) : (prom - x);
      if (dif > umbral) {
         if (f->rechazos < MAX_RECHAZOS) {
            f->rechazos++;
            return prom;               // Posible pico: todavía no entra al promedio.
         }
         // Tras MAX_RECHAZOS seguidos es un cambio real: se aceptan todas las
         // muestras hasta que el promedio lo alcance.
      } else {
         f->rechazos = 0;              // Muestra normal: termina la secuencia.
      }
   }
   f->suma -= f->buf[f->idx];          // Sale la muestra más antigua.
   f->buf[f->idx] = x;
   f->suma += x;                       // Entra la nueva.
   f->idx = (f->idx + 1) & (FILTRO_N - 1);
   if (f->llenas < FILTRO_N) f->llenas++;
   return x;
}

/**
 * @brief ISR del Timer1: base de tiempo de 10 ms y muestreo de los cuatro canales.
 *
 * Bandera: TMR1IF (PIR1<0>), la borra el compilador al salir. Habilitación:
 * TMR1IE (PIE1<0>), PEIE y GIE. Duración aproximada: 4 x (20 us de adquisición
 * + 44 us de conversión) + despachador = 270 us, el 2,7 % del período.
 */
#INT_TIMER1
void isr_timer1(void)
{
   unsigned int8  c;
   unsigned int16 x;
   unsigned int16 umbral;

   set_timer1(T1_PRECARGA + get_timer1());   // Compensa la latencia de entrada.
   g_ticks++;

   for (c = 0; c < NUM_CANALES; c++) {
      set_adc_channel(c);
      delay_us(T_ADQ_US);
      x = read_adc();
      umbral = (c == CANAL_TEMPERATURA) ? UMBRAL_PICO_TEMP : 0;
      x = filtro_agregar(filtro(c), x, umbral);
      if (g_midiendo) g_acum[c] += x;
   }

   if (g_midiendo) {
      g_muestras_medicion++;
      if (g_muestras_medicion >= MUESTRAS_MEDICION) g_midiendo = 0;
   }

   if (++g_div_seg >= TICKS_POR_SEG) {        // Una vez por segundo.
      g_div_seg = 0;
      g_hist_temp[g_hist_idx] = g_f_temp.suma >> FILTRO_SHIFT;
      g_hist_idx = (g_hist_idx + 1) % ESTABILIDAD_VENTANA;
      if (g_hist_llenas < ESTABILIDAD_VENTANA) g_hist_llenas++;
   }
}

/**
 * @brief Configura el ADC y el Timer1, y habilita la interrupción del Timer1.
 *
 * ADC: AN0 a AN3 analógicos (ANSEL = 0x0F, ANSELH = 0x00: PORTB digital para
 * el teclado), referencia VDD/VSS, reloj Fosc/32 (TAD = 4 us). El PIC16F887
 * solo ofrece Fosc/2, Fosc/8, Fosc/32 y FRC; con 8 MHz, Fosc/8 daría 1 us,
 * menos que el mínimo de 1,6 us, así que se usa Fosc/32. Timer1: reloj interno Fosc/4 con preescalador
 * 1:8 (4 us por cuenta), precargado para desbordar cada 10 ms.
 */
void sensores_init(void)
{
   unsigned int8 c;
   unsigned int8 i;
   filtro_t *f;

   for (c = 0; c < NUM_CANALES; c++) {
      f = filtro(c);
      for (i = 0; i < FILTRO_N; i++) f->buf[i] = 0;
      f->suma = 0;
      f->idx = 0;
      f->llenas = 0;
      f->rechazos = 0;
   }
   setup_adc_ports(sAN0 | sAN1 | sAN2 | sAN3 | VSS_VDD);
   setup_adc(ADC_CLOCK_DIV_32);
   setup_timer_1(T1_INTERNAL | T1_DIV_BY_8);
   set_timer1(T1_PRECARGA);
   clear_interrupt(INT_TIMER1);
   enable_interrupts(INT_TIMER1);
}

/**
 * @brief Promedio móvil de un canal, en cuentas del ADC.
 *
 * La suma es de 16 bits y la modifica la ISR, así que se lee con la
 * interrupción del Timer1 deshabilitada para no obtener un byte viejo y uno nuevo.
 */
unsigned int16 sensores_promedio(unsigned int8 canal)
{
   unsigned int16 s;
   disable_interrupts(INT_TIMER1);
   s = filtro(canal)->suma;
   enable_interrupts(INT_TIMER1);
   return s >> FILTRO_SHIFT;
}

/** @brief Ticks de 10 ms desde el arranque, leídos de forma atómica. */
unsigned int16 tiempo_ticks(void)
{
   unsigned int16 t;
   disable_interrupts(INT_TIMER1);
   t = g_ticks;
   enable_interrupts(INT_TIMER1);
   return t;
}

/**
 * @brief Temperatura del grano en °C.
 *
 * T = N x 5 / 1023 / (0,01 x 9,2) = N x 0,0531 °C por cuenta, más la
 * corrección de un punto guardada en EEPROM.
 */
float sensores_temperatura_c(void)
{
   return sensores_temp_desde_volt(sensores_promedio(CANAL_TEMPERATURA) * (VREF_V / ADC_MAX));
}

/** @brief Convierte el voltaje de AN1 en temperatura (°C), con la corrección de un punto. */
float sensores_temp_desde_volt(float v)
{
   return v / (LM35_V_POR_C * GANANCIA_LM35) + g_offset_temp;
}

/** @brief Fija la corrección de un punto del LM35 (°C). */
void sensores_set_offset_temp(float off)
{
   g_offset_temp = off;
}

/**
 * @brief Masa neta de la muestra en gramos (descontando la tara).
 *
 * m = (N - N_tara) x 5 / 1023 / 0,0077 = 0,635 g por cuenta.
 */
float sensores_masa_g(void)
{
   return sensores_masa_desde_volt(sensores_promedio(CANAL_MASA) * (VREF_V / ADC_MAX));
}

/** @brief Convierte el voltaje de AN2 en masa neta (g), descontando la tara. */
float sensores_masa_desde_volt(float v)
{
   float m = (v - g_tara * (VREF_V / ADC_MAX)) / MASA_V_POR_G;
   return (m < 0.0) ? 0.0 : m;
}

/** @brief Guarda la lectura actual de la celda de carga como tara (celda vacía). */
void sensores_tarar(void)
{
   g_tara = sensores_promedio(CANAL_MASA);
}

/** @brief Voltaje acondicionado de la celda capacitiva (V). */
float sensores_vcap_v(void)
{
   return sensores_promedio(CANAL_CAPACITIVO) * (VREF_V / ADC_MAX);
}

/** @brief Voltaje de la batería (V), deshaciendo el divisor 100 k / 47 k. */
float sensores_bateria_v(void)
{
   return sensores_promedio(CANAL_BATERIA) * (VREF_V / ADC_MAX) * DIVISOR_BATERIA;
}

/** @brief Carga aproximada de la batería 2S: 6,4 V = 0 % y 8,4 V = 100 %. */
unsigned int8 sensores_bateria_pct(void)
{
   float v = sensores_bateria_v();
   if (v <= 6.4) return 0;
   if (v >= 8.4) return 100;
   return (unsigned int8)((v - 6.4) * 50.0);
}

/**
 * @brief Indica si la temperatura está estable.
 *
 * Estable = las últimas 6 lecturas (una por segundo, 5 s de ventana) difieren
 * entre sí menos de 0,2 °C.
 */
int1 sensores_temp_estable(void)
{
   unsigned int16 mn = 0xFFFF;
   unsigned int16 mx = 0;
   unsigned int8 i;

   if (g_hist_llenas < ESTABILIDAD_VENTANA) return 0;
   disable_interrupts(INT_TIMER1);
   for (i = 0; i < ESTABILIDAD_VENTANA; i++) {
      if (g_hist_temp[i] < mn) mn = g_hist_temp[i];
      if (g_hist_temp[i] > mx) mx = g_hist_temp[i];
   }
   enable_interrupts(INT_TIMER1);
   return (mx - mn) < ESTABILIDAD_CUENTAS;
}

/** @brief Inicia el promedio de MUESTRAS_MEDICION muestras (0,64 s) en la ISR. */
void sensores_medicion_iniciar(void)
{
   unsigned int8 c;
   disable_interrupts(INT_TIMER1);
   for (c = 0; c < NUM_CANALES; c++) g_acum[c] = 0;
   g_muestras_medicion = 0;
   g_midiendo = 1;
   enable_interrupts(INT_TIMER1);
}

/** @brief Devuelve 1 cuando la ISR terminó de acumular las muestras. */
int1 sensores_medicion_lista(void)
{
   return !g_midiendo;
}

/** @brief Promedio de la medición de un canal, en voltios. */
float sensores_medicion_volt(unsigned int8 canal)
{
   return ((float)g_acum[canal] / MUESTRAS_MEDICION) * (VREF_V / ADC_MAX);
}
