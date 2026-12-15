/**
 * @file    config.h
 * @brief   Configuración del PIC16F887, asignación de pines y constantes del sistema.
 *
 * Este archivo es el único lugar donde se fijan los fusibles, el reloj, los
 * pines y los valores numéricos de diseño. Los demás módulos solo usan las
 * constantes definidas aquí.
 *
 * Reloj: oscilador interno de 8 MHz (fusible INTRC_IO). Con él:
 *  - Ciclo de instrucción: Tcy = 4 / 8 MHz = 0,5 us.
 *  - Timer1 con preescalador 1:8 cuenta cada 4 us.
 *  - Timer2 sin preescalador, PR2 = 19, da el PWM de 100 kHz.
 *  - EUSART a 9600 baudios: SPBRG = 51 con BRGH = 1 (error +0,16 %).
 *
 * @author  Gabriel Fernando Mosquera
 * @date    2026
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <16F887.h>
#device *=16                   ///< Punteros de 16 bits: llegan a los 368 bytes de RAM (bancos 2 y 3).
#device ADC=10                 ///< Resultado del ADC de 10 bits.
#device PASS_STRINGS=IN_RAM    ///< Permite pasar cadenas constantes a funciones.

#fuses INTRC_IO, NOWDT, PUT, MCLR, NOPROTECT, NOCPD, BROWNOUT, BORV40, NOIESO, NOFCMEN, NOLVP, NODEBUG
#use delay(internal=8MHz)
#use rs232(UART1, baud=9600, bits=8, parity=N, stop=1, ERRORS)
#use fast_io(B)

#include <stdlib.h>
#include <string.h>

/** @name Pines de la pantalla LCD (bus de 4 bits en PORTD, librería lcd.c de CCS) */
///@{
#define LCD_ENABLE_PIN  PIN_D0
#define LCD_RS_PIN      PIN_D1
#define LCD_RW_PIN      PIN_D2
#define LCD_DATA4       PIN_D4
#define LCD_DATA5       PIN_D5
#define LCD_DATA6       PIN_D6
#define LCD_DATA7       PIN_D7
///@}

/** @name Actuadores */
///@{
#define PIN_LED_ROJO      PIN_E0   ///< Humedad por encima del set point alto.
#define PIN_LED_AMARILLO  PIN_E1   ///< Humedad por debajo del set point bajo.
#define PIN_LED_VERDE     PIN_E2   ///< Humedad dentro del rango.
#define PIN_BUZZER        PIN_C0   ///< Buzzer activo (a través de 2N2222A).
///@}

/** @name Canales del ADC */
///@{
#define CANAL_CAPACITIVO  0   ///< AN0: celda capacitiva acondicionada.
#define CANAL_TEMPERATURA 1   ///< AN1: LM35 amplificado y filtrado.
#define CANAL_MASA        2   ///< AN2: salida del INA125P.
#define CANAL_BATERIA     3   ///< AN3: divisor 100 k / 47 k de la batería.
#define NUM_CANALES       4   ///< Canales muestreados por la ISR del Timer1.
///@}

/** @name ADC y conversión a unidades físicas */
///@{
#define VREF_V            5.0     ///< Referencia del ADC (VDD del LM2940).
#define ADC_MAX           1023.0  ///< Cuenta máxima del ADC de 10 bits.
#define GANANCIA_LM35     9.2     ///< 1 + 82 k / 10 k.
#define LM35_V_POR_C      0.01    ///< 10 mV/°C.
#define MASA_V_POR_G      0.0077  ///< INA125P: 1542 x 1 mV/V x 5 V / 1000 g.
#define DIVISOR_BATERIA   3.128   ///< (100 k + 47 k) / 47 k.
#define T_ADQ_US          20      ///< Tiempo de adquisición tras cambiar de canal.
///@}

/** @name Filtro digital de promedio móvil */
///@{
#define FILTRO_N          16      ///< Muestras del promedio móvil (potencia de 2).
#define FILTRO_SHIFT      4       ///< log2(FILTRO_N): división por desplazamiento.
#define UMBRAL_PICO_TEMP  19      ///< 1 °C en cuentas (1 / 0,0531): rechazo de picos.
#define MAX_RECHAZOS      8       ///< Tras 8 rechazos seguidos se acepta el cambio.
#define MUESTRAS_MEDICION 64      ///< Muestras promediadas al medir.
#define ESTABILIDAD_CUENTAS 4     ///< 0,2 °C en cuentas: criterio de estabilidad.
#define ESTABILIDAD_VENTANA 6     ///< 6 lecturas, una por segundo (5 s de ventana).
///@}

/** @name Temporización (Timer1) */
///@{
#define T1_PRECARGA       63036   ///< 65536 - 2500: desborde cada 10 ms (2500 x 4 us).
#define TICKS_POR_SEG     100     ///< Ticks de 10 ms por segundo.
#define TICKS_REFRESCO    25      ///< Refresco de la LCD cada 250 ms.
#define TICKS_REPOSO      6000    ///< 60 s sin teclas: modo de bajo consumo.
#define TICKS_RESULTADO   3000    ///< 30 s mostrando el resultado.
#define TICKS_ESTABILIZAR 3000    ///< 30 s como máximo esperando estabilidad.
///@}

/** @name PWM (Timer2 y módulos CCP) */
///@{
#define PWM_PR2           19      ///< F_PWM = 8 MHz / (4 x 1 x 20) = 100 kHz.
#define PWM_DUTY_MAX      80      ///< 4 x (PR2 + 1): 100 % de ciclo útil.
#define PWM_DUTY_EXC      40      ///< 50 % para la excitación de la celda (CCP1).
#define BRILLO_NORMAL     80      ///< Brillo de la LCD en uso (porcentaje).
///@}

/** @name Celda de medición y modelo de humedad */
///@{
#define VOL_CELDA_CM3     260.0   ///< Volumen enrasado de la celda de PVC.
#define MASA_MIN_G        60.0    ///< Por debajo de esta masa la celda se considera vacía.
#define RHO_MIN           360.0   ///< Densidad mínima aceptada (kg/m3).
#define RHO_MAX           450.0   ///< Densidad máxima aceptada (kg/m3).
#define T_REF_C           25.0    ///< Temperatura de referencia del modelo.
///@}

/** @name Valores por defecto (se guardan en EEPROM la primera vez) */
///@{
#define DEF_HMIN          10.0    ///< Set point bajo de humedad (%).
#define DEF_HMAX          12.0    ///< Set point alto de humedad (%).
#define DEF_TMAX          32.0    ///< Temperatura máxima de la muestra (°C).
#define DEF_A0            3.0     ///< Coeficientes provisionales: se reemplazan
#define DEF_A1            4.4     ///< con los de la calibración (comando CAL).
#define DEF_A2            0.0
#define DEF_A3            0.10
///@}

#endif
