/**
 * @file    humedad.c
 * @brief   Implementación del modelo de humedad.
 *
 * Los coeficientes y los set points viven en la estructura de configuración
 * (almacenamiento.h), que se carga de la EEPROM al arrancar.
 */
#include "humedad.h"

/**
 * @brief Densidad aparente de la muestra.
 * @param masa_g Masa neta del volumen enrasado de la celda (g).
 * @return Densidad en kg/m3 (g/cm3 x 1000).
 */
float humedad_densidad(float masa_g)
{
   return masa_g / VOL_CELDA_CM3 * 1000.0;
}

/**
 * @brief Comprueba que la densidad corresponda a café pergamino bien enrasado.
 *
 * El pergamino seco tiene unos 401 kg/m3. Fuera de 360 a 450 kg/m3 la celda
 * está mal llenada o la muestra no es pergamino, y no se mide.
 */
int1 humedad_densidad_valida(float rho)
{
   return (rho >= RHO_MIN && rho <= RHO_MAX);
}

/**
 * @brief Calcula la humedad en base húmeda (%).
 * @param vc  Voltaje acondicionado de la celda capacitiva (V).
 * @param rho Densidad aparente (kg/m3).
 * @param t   Temperatura del grano (°C).
 */
float humedad_calcular(float vc, float rho, float t)
{
   return g_cfg.a[0] + g_cfg.a[1] * vc + g_cfg.a[2] * rho + g_cfg.a[3] * (t - T_REF_C);
}

/**
 * @brief Clasifica la humedad con los set points que el usuario ingresó.
 */
estado_h_t humedad_clasificar(float h)
{
   if (h > g_cfg.hmax) return H_HUMEDO;
   if (h < g_cfg.hmin) return H_SOBRESECO;
   return H_OPTIMO;
}
