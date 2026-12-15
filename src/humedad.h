/**
 * @file    humedad.h
 * @brief   Modelo de cálculo de la humedad y clasificación según los set points.
 *
 * Modelo (regresión lineal múltiple, ajustada en la calibración):
 * @f[ H = a_0 + a_1 V_C + a_2 \rho + a_3 (T - 25) @f]
 * donde V_C es el voltaje de la celda capacitiva (V), rho la densidad aparente
 * (kg/m3) y T la temperatura del grano (°C).
 */
#ifndef HUMEDAD_H
#define HUMEDAD_H

/** @brief Resultado de comparar la humedad con los set points. */
typedef enum {
   H_SOBRESECO = 0,  ///< H < set point bajo: LED amarillo.
   H_OPTIMO    = 1,  ///< Set point bajo <= H <= set point alto: LED verde.
   H_HUMEDO    = 2   ///< H > set point alto: LED rojo.
} estado_h_t;

float      humedad_densidad(float masa_g);
int1       humedad_densidad_valida(float rho);
float      humedad_calcular(float vc, float rho, float t);
estado_h_t humedad_clasificar(float h);

#endif
