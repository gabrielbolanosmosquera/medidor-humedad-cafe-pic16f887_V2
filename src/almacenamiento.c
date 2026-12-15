/**
 * @file    almacenamiento.c
 * @brief   Lectura y escritura de la configuración y de los registros en EEPROM.
 */
#include "almacenamiento.h"

/** Configuración activa (copia en RAM de la EEPROM). */
cfg_t g_cfg;

/** @brief Escribe n bytes consecutivos en la EEPROM. */
static void ee_escribir(unsigned int8 dir, unsigned int8 *p, unsigned int8 n)
{
   unsigned int8 i;
   for (i = 0; i < n; i++) {
      if (read_eeprom(dir + i) != p[i])   // Solo escribe lo que cambió (alarga la vida útil).
         write_eeprom(dir + i, p[i]);
   }
}

/** @brief Lee n bytes consecutivos de la EEPROM. */
static void ee_leer(unsigned int8 dir, unsigned int8 *p, unsigned int8 n)
{
   unsigned int8 i;
   for (i = 0; i < n; i++) p[i] = read_eeprom(dir + i);
}

/**
 * @brief Carga la configuración. La primera vez escribe los valores por defecto.
 */
void cfg_cargar(void)
{
   if (read_eeprom(EE_MARCA) != MARCA_VALIDA) {
      g_cfg.hmin = DEF_HMIN;
      g_cfg.hmax = DEF_HMAX;
      g_cfg.tmax = DEF_TMAX;
      g_cfg.a[0] = DEF_A0;
      g_cfg.a[1] = DEF_A1;
      g_cfg.a[2] = DEF_A2;
      g_cfg.a[3] = DEF_A3;
      g_cfg.offset_temp = 0.0;
      g_cfg.lote = 1;
      cfg_guardar();
      write_eeprom(EE_IDX_REG, 0);
      write_eeprom(EE_MARCA, MARCA_VALIDA);
   } else {
      ee_leer(EE_CFG, (unsigned int8 *)&g_cfg, sizeof(cfg_t));
   }
}

/** @brief Guarda la configuración actual en la EEPROM. */
void cfg_guardar(void)
{
   ee_escribir(EE_CFG, (unsigned int8 *)&g_cfg, sizeof(cfg_t));
}

/**
 * @brief Guarda un registro en el anillo de 16 posiciones (sobrescribe el más viejo).
 */
void registro_guardar(registro_t *r)
{
   unsigned int8 idx = read_eeprom(EE_IDX_REG) % NUM_REGISTROS;
   ee_escribir(EE_REGISTROS + idx * sizeof(registro_t), (unsigned int8 *)r, sizeof(registro_t));
   write_eeprom(EE_IDX_REG, (idx + 1) % NUM_REGISTROS);
}

/**
 * @brief Lee el registro n contando hacia atrás (0 = el más reciente).
 * @return 0 si la posición está vacía (lote 0xFFFF).
 */
int1 registro_leer(unsigned int8 n, registro_t *r)
{
   unsigned int8 idx = (read_eeprom(EE_IDX_REG) + NUM_REGISTROS - 1 - (n % NUM_REGISTROS)) % NUM_REGISTROS;
   ee_leer(EE_REGISTROS + idx * sizeof(registro_t), (unsigned int8 *)r, sizeof(registro_t));
   return (r->lote != 0xFFFF);
}
