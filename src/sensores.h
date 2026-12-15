/**
 * @file    sensores.h
 * @brief   Adquisición de los sensores analógicos y filtro digital de promedio móvil.
 *
 * La ISR del Timer1 se ejecuta cada 10 ms, lee los cuatro canales del ADC y
 * guarda cada lectura en un buffer circular de 16 posiciones por canal. El
 * programa principal solo consulta los promedios, nunca lee el ADC directamente.
 *
 * Para el LM35 se rechazan las muestras que se alejan más de 1 °C del promedio
 * (picos aislados). Si llegan 8 rechazos seguidos (80 ms) es un cambio real de
 * temperatura: desde ahí se aceptan las muestras hasta que el promedio lo alcance.
 */
#ifndef SENSORES_H
#define SENSORES_H

/**
 * @brief Estado de un filtro de promedio móvil de FILTRO_N muestras.
 *
 * La suma se actualiza de forma incremental (se suma la muestra nueva y se
 * resta la que sale), así el promedio cuesta una resta, una suma y un
 * desplazamiento de 4 bits, sin recorrer el buffer.
 */
typedef struct {
   unsigned int16 buf[FILTRO_N]; ///< Últimas FILTRO_N lecturas del ADC.
   unsigned int16 suma;          ///< Suma de buf; máximo 16 x 1023 = 16368.
   unsigned int8  idx;           ///< Posición donde se escribe la próxima muestra.
   unsigned int8  llenas;        ///< Muestras válidas (0 a FILTRO_N).
   unsigned int8  rechazos;      ///< Rechazos seguidos por umbral de pico.
} filtro_t;

void  sensores_init(void);
unsigned int16 sensores_promedio(unsigned int8 canal);
unsigned int16 tiempo_ticks(void);

float sensores_temperatura_c(void);
float sensores_temp_desde_volt(float v);
float sensores_masa_g(void);
float sensores_masa_desde_volt(float v);
float sensores_vcap_v(void);
float sensores_bateria_v(void);
unsigned int8 sensores_bateria_pct(void);
void  sensores_tarar(void);
void  sensores_set_offset_temp(float off);
int1  sensores_temp_estable(void);

void  sensores_medicion_iniciar(void);
int1  sensores_medicion_lista(void);
float sensores_medicion_volt(unsigned int8 canal);

#endif
