/**
 * @file    bluetooth.h
 * @brief   Comunicación EUSART con el módulo HC-05 (TX y RX, 9600 baudios, 8N1).
 *
 * Cálculo del baud rate (asíncrono, BRGH = 1, BRG16 = 0):
 * @f[ SPBRG = \frac{F_{osc}}{16 \cdot baud} - 1 = \frac{8\,000\,000}{16 \cdot 9600} - 1 = 51{,}08 \rightarrow 51 @f]
 * @f[ baud_{real} = \frac{8\,000\,000}{16 \cdot (51 + 1)} = 9615\ \text{baudios},\ error = +0{,}16\,\% @f]
 *
 * Protocolo de texto, una orden por línea (terminada en \\r o \\n):
 * | Orden                 | Acción                                       |
 * |-----------------------|----------------------------------------------|
 * | ?                     | Responde el estado y los set points          |
 * | SP,hmin,hmax          | Cambia los set points de humedad             |
 * | TMAX,t                | Cambia la temperatura máxima de la muestra   |
 * | LOTE,n                | Cambia el número de lote                     |
 * | CAL,a0,a1,a2,a3       | Carga los coeficientes de la calibración     |
 * | TOFF,x                | Corrección de un punto del LM35 (°C)         |
 * | LIVE,1 / LIVE,0       | Activa o detiene el envío de datos cada 1 s  |
 * | LOG                   | Envía los 16 últimos registros               |
 *
 * El equipo responde OK o ERR, y envía un registro al terminar cada medición:
 * @verbatim REG;LOTE=12;H=11.4;T=24.1;RHO=404;EST=OPTIMO @endverbatim
 */
#ifndef BLUETOOTH_H
#define BLUETOOTH_H

void bt_init(void);
void bt_procesar(void);
int1 bt_live(void);
void bt_enviar_registro(registro_t *r);
void bt_enviar_vivo(float t, float m, float h, int1 cargada);

#endif
