/**
 * @file    pwm.h
 * @brief   Módulos CCP1 y CCP2 en modo PWM, con Timer2 como base.
 *
 * Cálculos (Fosc = 8 MHz, preescalador de Timer2 = 1):
 * @f[ T_{PWM} = (PR2 + 1) \cdot 4 \cdot T_{osc} \cdot pre = 20 \cdot 0{,}5\,\mu s = 10\,\mu s \Rightarrow 100\,kHz @f]
 * @f[ Resolución = \log_2(4 (PR2 + 1)) = \log_2(80) = 6{,}3\ bits @f]
 * Ciclo útil: valor de 10 bits CCPRxL:DCxB; 40 = 50 %, 80 = 100 %.
 *
 * - CCP1 (RC2): onda cuadrada de 100 kHz al 50 % que excita la celda capacitiva.
 * - CCP2 (RC1): brillo de la retroiluminación de la LCD (0 a 100 %).
 */
#ifndef PWM_H
#define PWM_H

void pwm_init(void);
void pwm_brillo(unsigned int8 pct);

#endif
