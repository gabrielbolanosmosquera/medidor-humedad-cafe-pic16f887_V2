/* Simulación de los periféricos del PIC16F887 y de las funciones de CCS
 * para ejecutar el firmware real en un PC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <unistd.h>
#include <sys/wait.h>

#define int1  unsigned char
#define int8  char
#define int16 short
#define int32 int
#define TRUE 1

enum { PIN_D0, PIN_D1, PIN_D2, PIN_D4, PIN_D5, PIN_D6, PIN_D7, PIN_E0, PIN_E1, PIN_E2, PIN_C0, NPINES };
#define sAN0 1
#define sAN1 2
#define sAN2 4
#define sAN3 8
#define VSS_VDD 0
#define ADC_CLOCK_DIV_32 32
#define T1_INTERNAL 0
#define T1_DIV_BY_8 0
#define T2_DIV_BY_1 0
#define CCP_PWM 0
#define INT_TIMER1 1
#define INT_RB 2
#define INT_RDA 3
#define GLOBAL 4
#define OSC_8MHZ 0

/* ---------- estado simulado ---------- */
double sim_volt[4];            /* voltaje en AN0..AN3 */
double sim_ruido[4];           /* desviación del ruido en V */
int    sim_pico_temp = 0;      /* si > 0, la próxima lectura de AN1 lleva un pico de este número de cuentas */
int    sim_canal = 0;
int    sim_adc_div = 0;
long long sim_us = 0;          /* tiempo simulado */
long long sim_t1_us = 0;
int    sim_int[5];             /* habilitación de interrupciones */
int    sim_en_isr = 0;
long   sim_isr_t1 = 0;
int    sim_pin[NPINES];
int    sim_buzzer_pulsos = 0;
unsigned short sim_pwm1 = 0, sim_pwm2 = 0;
int    sim_pr2 = 0;
unsigned char sim_ee[256];
char   sim_lcd[2][17];
int    sim_lcd_x = 0, sim_lcd_y = 0;
char   sim_tx[8192]; int sim_tx_len = 0;
char   sim_rx_c = 0;
int    sim_latch_b = 0;
int    sim_tecla_fila = -1, sim_tecla_col = -1;
long long sim_tecla_hasta = 0;
int    sim_dormidas = 0;
unsigned short sim_pwm2_en_sueno = 0xFFFF;
char   sim_tecla_despertar = '5';

static double gauss(void) {
   double u1 = (rand() + 1.0) / (RAND_MAX + 2.0), u2 = (rand() + 1.0) / (RAND_MAX + 2.0);
   return sqrt(-2 * log(u1)) * cos(6.283185307 * u2);
}

void isr_timer1(void);
void isr_teclado(void);
void isr_rda(void);

static void sim_avanzar_us(long long us) {
   sim_us += us;
   if (sim_en_isr) return;
   while (sim_us - sim_t1_us >= 10000) {
      sim_t1_us += 10000;
      if (sim_int[GLOBAL] && sim_int[INT_TIMER1]) {
         sim_en_isr = 1; isr_timer1(); sim_isr_t1++; sim_en_isr = 0;
      }
   }
}

static void setup_adc_ports(int a) {}
static void setup_adc(int d) { sim_adc_div = d; }
static void setup_timer_1(int a) {}
static void set_timer1(unsigned short v) {}
static unsigned short get_timer1(void) { return 0; }
static void clear_interrupt(int i) {}
static void enable_interrupts(int i) { sim_int[i] = 1; }
static void disable_interrupts(int i) { sim_int[i] = 0; }
static void set_adc_channel(int c) { sim_canal = c; }
static unsigned short read_adc(void) {
   double v = sim_volt[sim_canal] + sim_ruido[sim_canal] * gauss();
   long n = lround(v / 5.0 * 1023.0);
   if (sim_canal == 1 && sim_pico_temp) { n += sim_pico_temp; sim_pico_temp = 0; }
   if (n < 0) n = 0;
   if (n > 1023) n = 1023;
   sim_avanzar_us(44);
   return (unsigned short)n;
}
static void delay_us(long u) { sim_avanzar_us(u); }
char   sim_hist[4096]; int sim_hist_len = 0;   /* textos que estuvieron visibles en la LCD */
static void sim_registrar_lcd(void) {
   char l[40]; snprintf(l, sizeof l, "%s|%s;", sim_lcd[0], sim_lcd[1]);
   if (sim_hist_len + 40 < (int)sizeof sim_hist && !strstr(sim_hist, l)) { strcpy(sim_hist + sim_hist_len, l); sim_hist_len += strlen(l); }
}
static void delay_ms(long m) { long i; sim_registrar_lcd(); for (i = 0; i < m; i++) sim_avanzar_us(1000); }
static void delay_cycles(int c) {}
static void pic_sleep(void);
#define sleep() pic_sleep()
static void output_high(int p) { if (p == PIN_C0 && !sim_pin[p]) sim_buzzer_pulsos++; sim_pin[p] = 1; }
static void output_low(int p) { sim_pin[p] = 0; }
static void output_bit(int p, int v) { if (v) output_high(p); else output_low(p); }
static void set_tris_b(int v) {}
static void port_b_pullups(int v) {}
static void output_b(int v) { sim_latch_b = v; }
static unsigned char input_b(void) {
   int filas = 0xF0;
   if (sim_tecla_fila >= 0 && sim_us < sim_tecla_hasta) {
      if (!((sim_latch_b >> sim_tecla_col) & 1)) filas &= ~(1 << (4 + sim_tecla_fila));
   }
   return (unsigned char)(filas | (sim_latch_b & 0x0F));
}
static int bit_test(int v, int b) { return (v >> b) & 1; }
static void setup_timer_2(int a, int pr2, int c) { sim_pr2 = pr2; }
static void setup_ccp1(int a) {}
static void setup_ccp2(int a) {}
static void set_pwm1_duty(unsigned short d) { sim_pwm1 = d; }
static void set_pwm2_duty(unsigned short d) { sim_pwm2 = d; }
static unsigned char read_eeprom(unsigned char a) { return sim_ee[a]; }
static void write_eeprom(unsigned char a, unsigned char v) { sim_ee[a] = v; }
static char sim_getc(void) { return sim_rx_c; }
#define getc() sim_getc()
static void setup_oscillator(int o) {}

/* LCD 16x2 */
static void lcd_init(void) { memset(sim_lcd, ' ', sizeof sim_lcd); sim_lcd[0][16] = sim_lcd[1][16] = 0; }
static void lcd_gotoxy(int x, int y) { sim_lcd_x = x - 1; sim_lcd_y = y - 1; }
static void lcd_putc(char c) {
   if (c == '\f') { lcd_init(); sim_lcd_x = sim_lcd_y = 0; return; }
   if (sim_lcd_x < 16 && sim_lcd_y < 2) sim_lcd[sim_lcd_y][sim_lcd_x] = c;
   sim_lcd_x++;
}
static void lcd_printf(const char *f, ...) {
   char b[64]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
   for (char *p = b; *p; p++) lcd_putc(*p);
}
static void uart_printf(const char *f, ...) {
   va_list a; va_start(a, f);
   sim_tx_len += vsnprintf(sim_tx + sim_tx_len, sizeof sim_tx - sim_tx_len, f, a);
   va_end(a);
}
