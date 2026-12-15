/**
 * @file    almacenamiento.h
 * @brief   Configuración y registros por lote en la EEPROM interna (256 bytes).
 *
 * Mapa de la EEPROM:
 * | Dirección | Contenido                                   |
 * |-----------|---------------------------------------------|
 * | 0x00      | Marca 0xA5 (configuración ya inicializada)  |
 * | 0x01-0x22 | Estructura cfg_t (34 bytes)                 |
 * | 0x3F      | Índice del próximo registro                 |
 * | 0x40-0xBF | 16 registros de 8 bytes (anillo)            |
 */
#ifndef ALMACENAMIENTO_H
#define ALMACENAMIENTO_H

#define EE_MARCA        0x00
#define EE_CFG          0x01
#define EE_IDX_REG      0x3F
#define EE_REGISTROS    0x40
#define NUM_REGISTROS   16
#define MARCA_VALIDA    0xA5

/** @brief Parámetros que el usuario puede cambiar y que sobreviven al apagado. */
typedef struct {
   float hmin;            ///< Set point bajo de humedad (%).
   float hmax;            ///< Set point alto de humedad (%).
   float tmax;            ///< Temperatura máxima de la muestra (°C).
   float a[4];            ///< Coeficientes a0 a a3 del modelo de humedad.
   float offset_temp;     ///< Corrección de un punto del LM35 (°C).
   unsigned int16 lote;   ///< Número del lote en curso.
} cfg_t;

/** @brief Registro de una medición (8 bytes). */
typedef struct {
   unsigned int16 lote;   ///< Número de lote.
   unsigned int16 h_x10;  ///< Humedad x 10 (114 = 11,4 %).
   unsigned int16 t_x10;  ///< Temperatura x 10.
   unsigned int16 rho;    ///< Densidad aparente (kg/m3).
} registro_t;

extern cfg_t g_cfg;

void cfg_cargar(void);
void cfg_guardar(void);
void registro_guardar(registro_t *r);
int1 registro_leer(unsigned int8 n, registro_t *r);

#endif
