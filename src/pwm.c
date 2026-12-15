/**
 * @file    pwm.c
 * @brief   Configuración de Timer2, CCP1 y CCP2.
 */
#include "pwm.h"

/**
 * @brief Configura Timer2 (PR2 = 19, sin preescalador) y ambos CCP en PWM.
 *
 * Registros que quedan escritos: T2CON = 0x04 (TMR2ON, pre 1:1), PR2 = 19,
 * CCP1CON = 0x0C (PWM, salida simple en P1A), CCP2CON = 0x0C (PWM),
 * CCPR1L:DC1B = 40 (50 %), CCPR2L:DC2B según el brillo.
 */
void pwm_init(void)
{
   setup_timer_2(T2_DIV_BY_1, PWM_PR2, 1);
   setup_ccp1(CCP_PWM);
   set_pwm1_duty((unsigned int16)PWM_DUTY_EXC);
   setup_ccp2(CCP_PWM);
   pwm_brillo(BRILLO_NORMAL);
}

/**
 * @brief Fija el brillo de la retroiluminación.
 * @param pct Brillo de 0 a 100 %; se convierte a 0 a 80 cuentas de ciclo útil.
 */
void pwm_brillo(unsigned int8 pct)
{
   if (pct > 100) pct = 100;
   set_pwm2_duty((unsigned int16)pct * PWM_DUTY_MAX / 100);
}
