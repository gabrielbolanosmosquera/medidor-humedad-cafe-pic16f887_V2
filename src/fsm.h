/**
 * @file    fsm.h
 * @brief   Máquina de estados que controla la interfaz y el ciclo de medición.
 *
 * | Estado          | Qué hace                                             | Sale con                         |
 * |-----------------|------------------------------------------------------|----------------------------------|
 * | EST_MENU        | Muestra T, masa y humedad en vivo; semáforo en vivo  | #, A, B, C, D o 60 s sin teclas  |
 * | EST_CONFIG      | Elige qué set point cambiar                          | 1, 2, 3 o *                      |
 * | EST_EDITAR      | Ingreso numérico de un set point o del lote          | # (guardar) o * (cancelar)       |
 * | EST_VERIFICAR   | Comprueba masa, densidad, T máxima y estabilidad     | Todo correcto, error o *         |
 * | EST_MIDIENDO    | Promedia 64 muestras y calcula la humedad            | Medición lista                   |
 * | EST_RESULTADO   | Muestra el resultado; semáforo y buzzer              | Cualquier tecla o 30 s           |
 * | EST_ERROR       | Muestra la causa del error                           | Cualquier tecla o 5 s            |
 * | EST_REPOSO      | Apaga LCD y LEDs y duerme (SLEEP); despierta con INT_RB | Cualquier tecla               |
 */
#ifndef FSM_H
#define FSM_H

/** @brief Estados de la máquina. */
typedef enum {
   EST_MENU = 0,
   EST_CONFIG,
   EST_EDITAR,
   EST_VERIFICAR,
   EST_MIDIENDO,
   EST_RESULTADO,
   EST_ERROR,
   EST_REPOSO
} estado_t;

/** @brief Valor que se está editando en EST_EDITAR. */
typedef enum {
   EDIT_LOTE = 0,   ///< Número de lote (entero).
   EDIT_HMIN,       ///< Set point bajo de humedad.
   EDIT_HMAX,       ///< Set point alto de humedad.
   EDIT_TMAX        ///< Temperatura máxima de la muestra.
} edicion_t;

void fsm_init(void);
void fsm_ejecutar(void);

#endif
