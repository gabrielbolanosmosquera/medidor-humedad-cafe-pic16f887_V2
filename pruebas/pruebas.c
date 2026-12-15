/* Banco de pruebas: ejecuta el firmware real con periféricos simulados.
 * Cada prueba corre en un proceso hijo (fork) para empezar desde el estado de reset. */
#include "sim_pic.h"
#include "fw_gen.c"

#define V_T(t)   ((t) * 0.092)                 /* salida de la etapa del LM35 */
#define V_M(g)   ((g) * 0.0077)                /* salida del INA125P */
#define V_BAT(v) ((v) / 3.128)
#define M_CELDA  120.0                         /* masa de la celda vacía (g) */

static char det[256];

static void pic_sleep(void) {                      /* SLEEP: registra y despierta con una tecla */
   extern void presionar_sin_correr(char);
   sim_dormidas++;
   sim_pwm2_en_sueno = sim_pwm2;
   presionar_sin_correr(sim_tecla_despertar);
}

static void ciclo(void) { fsm_ejecutar(); bt_procesar(); sim_avanzar_us(1000); }
static void correr_ms(long ms) { long i; for (i = 0; i < ms; i++) ciclo(); }

void presionar_sin_correr(char k) {
   int f, c;
   for (f = 0; f < 4; f++) for (c = 0; c < 4; c++) if (g_mapa[f][c] == k) { sim_tecla_fila = f; sim_tecla_col = c; }
   sim_tecla_hasta = sim_us + 120000;
   if (sim_int[GLOBAL] && sim_int[INT_RB]) isr_teclado();
}
static void presionar(char k) { presionar_sin_correr(k); correr_ms(400); }
static void teclas(const char *s) { while (*s) presionar(*s++); }
static void bt(const char *s) {
   while (*s) { sim_rx_c = *s++; isr_rda(); sim_avanzar_us(1042); }
   sim_rx_c = '\n'; isr_rda(); correr_ms(100);
}
static const char *lcd(int y) { return sim_lcd[y]; }
static int lcd_tiene(const char *t) { return strstr(sim_lcd[0], t) || strstr(sim_lcd[1], t); }
static void sensores(double t, double masa_total, double vc, double vbat) {
   sim_volt[0] = vc; sim_volt[1] = V_T(t); sim_volt[2] = V_M(masa_total); sim_volt[3] = V_BAT(vbat);
}
static void arrancar(void) {                   /* misma secuencia que main() */
   memset(sim_ee, 0xFF, sizeof sim_ee);
   sensores(25.0, M_CELDA, 0.5, 7.6);
   setup_oscillator(OSC_8MHZ);
   actuadores_init(); cfg_cargar(); sensores_set_offset_temp(g_cfg.offset_temp);
   pantalla_init(); pwm_init(); sensores_init(); teclado_init(); bt_init();
   enable_interrupts(GLOBAL);
   delay_ms(500); sensores_tarar(); buzzer_pitidos(1, 80); fsm_init();
   correr_ms(7000);                            /* llena la ventana de estabilidad (6 s) */
}
static double vc_para(double h) { return (h - DEF_A0) / DEF_A1; }
static void cargar_muestra(double h) { sensores(25.0, M_CELDA + 105.0, vc_para(h), 7.6); correr_ms(600); }

/* ------------------------------------------------------------ pruebas */
static int p_filtro_ruido(void) {
   double s = 0, s2 = 0, r = 0, r2 = 0, x; int i, n = 200;
   arrancar(); sim_ruido[1] = 0.030;           /* 30 mV ≈ 0,33 °C de ruido */
   correr_ms(1000);
   for (i = 0; i < n; i++) { correr_ms(10); x = sensores_temperatura_c(); s += x; s2 += x * x; }
   for (i = 0; i < n; i++) { sim_canal = 1; x = read_adc() * 5.0 / 1023.0 / 0.092; r += x; r2 += x * x; }
   double m = s / n, sd = sqrt(s2 / n - m * m), mr = r / n, sr = sqrt(r2 / n - mr * mr);
   sprintf(det, "σ cruda %.2f °C, σ filtrada %.2f °C, promedio %.2f °C", sr, sd, m);
   return sd < sr / 3 && fabs(m - 25.0) < 0.1;
}
static int p_picos(void) {
   double mx = 0, x; int i;
   arrancar();
   for (i = 0; i < 300; i++) { if (i % 50 == 0) sim_pico_temp = 60; correr_ms(10);
      x = fabs(sensores_temperatura_c() - 25.0); if (x > mx) mx = x; }
   sprintf(det, "6 picos de +3,2 °C; desviación máxima filtrada %.2f °C", mx);
   return mx < 0.2;
}
static int p_escalon(void) {
   int i; arrancar(); sim_volt[1] = V_T(27.0);
   for (i = 1; i <= 100; i++) { correr_ms(10); if (fabs(sensores_temperatura_c() - 27.0) < 0.15) break; }
   sprintf(det, "escalón real 25 → 27 °C aceptado en %d ms", i * 10);
   return i * 10 <= 300;
}
static int p_conv_temp(void) {
   double t[3] = {10, 25, 45}, e, em = 0; int i;
   arrancar();
   for (i = 0; i < 3; i++) { sim_volt[1] = V_T(t[i]); correr_ms(400); e = fabs(sensores_temperatura_c() - t[i]); if (e > em) em = e; }
   sprintf(det, "10, 25 y 45 °C; error máximo %.3f °C (resolución 0,053 °C)", em);
   return em <= 0.06;
}
static int p_masa(void) {
   arrancar(); sensores(25.0, M_CELDA + 105.0, 1.0, 7.6); correr_ms(400);
   double m = sensores_masa_g(), rho = humedad_densidad(m);
   sprintf(det, "tara con la celda vacía; 105 g → %.1f g, densidad %.0f kg/m³", m, rho);
   return fabs(m - 105.0) < 1.0 && humedad_densidad_valida(rho);
}
static int p_bateria(void) {
   arrancar(); int p = sensores_bateria_pct();
   sprintf(det, "7,6 V → %d %% (esperado 60 %%)", p);
   return p >= 58 && p <= 62;
}
static int p_modelo(void) {
   arrancar();
   double h = humedad_calcular(vc_para(11.0), 404, 25.0);
   int a = humedad_clasificar(9.0) == H_SOBRESECO, b = humedad_clasificar(11.0) == H_OPTIMO, c = humedad_clasificar(12.5) == H_HUMEDO;
   sprintf(det, "H(1,818 V) = %.2f %%; 9,0 → SOBRESECO, 11,0 → OPTIMO, 12,5 → HUMEDO", h);
   return fabs(h - 11.0) < 0.01 && a && b && c;
}
static int p_teclado(void) {
   const char *todas = "123A456B789C*0#D"; int i, ok = 0; char k;
   arrancar();
   for (i = 0; i < 16; i++) {
      presionar_sin_correr(todas[i]);
      k = teclado_leer(); if (k == todas[i]) ok++;
      correr_ms(50);
   }
   sprintf(det, "%d de 16 teclas leídas correctamente", ok);
   return ok == 16;
}
static int p_menu(void) {
   char l2v[17], l2c[17];
   arrancar(); strcpy(l2v, lcd(1));
   cargar_muestra(11.0); strcpy(l2c, lcd(1));
   sprintf(det, "vacía: \"%s\" | con grano: \"%s\" | LED verde=%d", l2v, l2c, sim_pin[PIN_E2]);
   return strstr(l2v, "#Medir") && strstr(l2c, "H:11.0% OPTIMO") && sim_pin[PIN_E2] && !sim_pin[PIN_E0];
}
static int p_setpoint(void) {
   int antes, despues;
   arrancar(); cargar_muestra(11.4); antes = sim_pin[PIN_E2];
   teclas("D2"); teclas("11C0#"); correr_ms(600);
   despues = sim_pin[PIN_E0];
   cfg_t leida; memcpy(&leida, &sim_ee[EE_CFG], sizeof leida);
   sprintf(det, "Hmax = %.1f (EEPROM %.1f); H = 11,4 %%: LED verde antes=%d, rojo después=%d", g_cfg.hmax, leida.hmax, antes, despues);
   return fabs(g_cfg.hmax - 11.0) < 1e-4 && fabs(leida.hmax - 11.0) < 1e-4 && antes && despues;
}
static int p_rango(void) {
   arrancar(); teclas("D2"); teclas("30"); sim_hist_len = 0; sim_hist[0] = 0; presionar('#');
   int msg = strstr(sim_hist, "FUERA DE RANGO") != NULL;
   sprintf(det, "Hmax = 30: mensaje FUERA DE RANGO=%d, Hmax sigue en %.1f", msg, g_cfg.hmax);
   return msg && fabs(g_cfg.hmax - 12.0) < 1e-4;
}
static int p_medicion(void) {
   arrancar(); cargar_muestra(11.0); sim_tx_len = 0; sim_tx[0] = 0; int bz0 = sim_buzzer_pulsos;
   presionar('#'); correr_ms(1500);
   registro_t r; int hay = registro_leer(0, &r);
   char *reg = strstr(sim_tx, "REG;");
   char linea[80] = ""; if (reg) { sscanf(reg, "%79[^\r]", linea); }
   sprintf(det, "LCD \"%s\"/\"%s\"; TX \"%s\"; EEPROM lote=%d H=%d; pitidos=%d",
           lcd(0), lcd(1), linea, hay ? r.lote : -1, hay ? r.h_x10 : -1, sim_buzzer_pulsos - bz0);
   return lcd_tiene("H:11.0%") && lcd_tiene("OPTIMO") && reg && strstr(linea, "H=11.0") &&
          strstr(linea, "EST=OPTIMO") && hay && r.h_x10 == 110 && sim_buzzer_pulsos - bz0 == 1;
}
static int p_err_vacia(void) {
   arrancar(); presionar('#'); correr_ms(200);
   sprintf(det, "celda vacía → \"%s\"", lcd(0)); return lcd_tiene("CELDA VACIA");
}
static int p_err_caliente(void) {
   arrancar(); sensores(40.0, M_CELDA + 105.0, vc_para(11.0), 7.6); correr_ms(600);
   presionar('#'); correr_ms(200);
   sprintf(det, "muestra a 40 °C → \"%s\"", lcd(0)); return lcd_tiene("MUESTRA CALIENTE");
}
static int p_err_densidad(void) {
   arrancar(); sensores(25.0, M_CELDA + 75.0, vc_para(11.0), 7.6); correr_ms(600);
   presionar('#'); correr_ms(200);
   sprintf(det, "75 g (288 kg/m³) → \"%s\"", lcd(0)); return lcd_tiene("LLENADO INCORR.");
}
static int p_bt_estado(void) {
   arrancar(); sim_tx_len = 0; bt("?");
   char l[100] = ""; sscanf(sim_tx, "%99[^\r]", l);
   sprintf(det, "\"?\" → \"%s\"", l); return strncmp(l, "EST;T=25.0", 10) == 0 && strstr(sim_tx, "OK");
}
static int p_bt_sp(void) {
   arrancar(); sim_tx_len = 0; bt("SP,9.5,11.5"); int ok1 = strstr(sim_tx, "OK") != NULL;
   double a = g_cfg.hmin, b = g_cfg.hmax; sim_tx_len = 0; bt("SP,13,11"); int err = strstr(sim_tx, "ERR") != NULL;
   sprintf(det, "SP,9.5,11.5 → OK (Hmin %.1f, Hmax %.1f); SP,13,11 → ERR=%d", a, b, err);
   return ok1 && fabs(a - 9.5) < 1e-4 && fabs(b - 11.5) < 1e-4 && err;
}
static int p_bt_cal(void) {
   arrancar(); bt("CAL,2.5,4.6,0.001,0.12");
   sprintf(det, "coeficientes cargados: %.3f, %.3f, %.3f, %.3f", g_cfg.a[0], g_cfg.a[1], g_cfg.a[2], g_cfg.a[3]);
   return fabs(g_cfg.a[1] - 4.6) < 1e-4 && fabs(g_cfg.a[3] - 0.12) < 1e-4;
}
static int p_bt_live(void) {
   int n = 0; char *p; arrancar(); cargar_muestra(11.0); bt("LIVE,1"); sim_tx_len = 0; sim_tx[0] = 0; correr_ms(3000);
   for (p = sim_tx; (p = strstr(p, "LIVE;")); p++) n++;
   sprintf(det, "LIVE,1 → %d líneas en 3 s", n); return n >= 2 && n <= 4;
}
static int p_bt_log(void) {
   int n = 0; char *p; arrancar(); cargar_muestra(11.0);
   presionar('#'); correr_ms(1500); presionar('*'); correr_ms(300);
   presionar('#'); correr_ms(1500); presionar('*'); correr_ms(300);
   sim_tx_len = 0; sim_tx[0] = 0; bt("LOG");
   for (p = sim_tx; (p = strstr(p, "REG;")); p++) n++;
   sprintf(det, "2 mediciones → LOG devuelve %d registros", n); return n == 2;
}
static int p_reposo(void) {
   arrancar(); correr_ms(61000);
   sprintf(det, "60 s sin teclas → SLEEP=%d, brillo en reposo=%u, brillo al despertar=%u, LCD \"%s\"",
           sim_dormidas, sim_pwm2_en_sueno, sim_pwm2, lcd(1));
   return sim_dormidas == 1 && sim_pwm2_en_sueno == 0 && sim_pwm2 == 64;
}
static int p_pwm(void) {
   arrancar();
   sprintf(det, "PR2=%d, CCP1=%u (50 %%), CCP2=%u (80 %%)", sim_pr2, sim_pwm1, sim_pwm2);
   return sim_pr2 == 19 && sim_pwm1 == 40 && sim_pwm2 == 64;
}
static int p_timer(void) {
   arrancar(); long a = sim_isr_t1; long long u0 = sim_us; correr_ms(10000);
   double seg = (sim_us - u0) / 1e6, f = (sim_isr_t1 - a) / seg;
   sprintf(det, "%.2f s simulados → %ld interrupciones del Timer1 (%.1f por segundo)", seg, sim_isr_t1 - a, f);
   return fabs(f - 100.0) < 1.0;
}

struct { const char *id, *modulo, *nombre; int (*f)(void); } P[] = {
   {"P01", "sensores", "Filtro de promedio móvil con ruido", p_filtro_ruido},
   {"P02", "sensores", "Rechazo de picos del LM35", p_picos},
   {"P03", "sensores", "Aceptación de un cambio real de temperatura", p_escalon},
   {"P04", "sensores", "Conversión cuentas → temperatura", p_conv_temp},
   {"P05", "sensores / humedad", "Tara, masa y densidad aparente", p_masa},
   {"P06", "sensores", "Nivel de batería", p_bateria},
   {"P07", "humedad", "Modelo de humedad y clasificación", p_modelo},
   {"P08", "teclado", "Lectura de las 16 teclas", p_teclado},
   {"P09", "fsm / pantalla / actuadores", "Pantalla MENU y semáforo en vivo", p_menu},
   {"P10", "fsm / teclado / almacenamiento", "Set point por teclado y respuesta del actuador", p_setpoint},
   {"P11", "fsm", "Rechazo de set point fuera de rango", p_rango},
   {"P12", "fsm / todos", "Medición completa", p_medicion},
   {"P13", "fsm", "Error: celda vacía", p_err_vacia},
   {"P14", "fsm", "Error: muestra caliente", p_err_caliente},
   {"P15", "fsm / humedad", "Error: densidad fuera de rango", p_err_densidad},
   {"P16", "bluetooth", "Orden ? (estado)", p_bt_estado},
   {"P17", "bluetooth", "Orden SP y validación", p_bt_sp},
   {"P18", "bluetooth / almacenamiento", "Orden CAL", p_bt_cal},
   {"P19", "bluetooth", "Envío periódico LIVE", p_bt_live},
   {"P20", "bluetooth / almacenamiento", "Registros en EEPROM y orden LOG", p_bt_log},
   {"P21", "fsm / pwm / teclado", "Reposo (SLEEP) y despertar por INT_RB", p_reposo},
   {"P22", "pwm", "Configuración del PWM", p_pwm},
   {"P23", "sensores", "Base de tiempo del Timer1", p_timer},
};

int main(void) {
   int i, n = sizeof P / sizeof P[0], ok = 0;
   for (i = 0; i < n; i++) {
      int fd[2]; if (pipe(fd) != 0) { perror("pipe"); return 2; }
      pid_t pid = fork();
      if (pid == 0) {
         srand(1234 + i); close(fd[0]);
         int r = P[i].f();
         dprintf(fd[1], "%s", det); close(fd[1]);
         _exit(r ? 0 : 1);
      }
      close(fd[1]);
      char buf[512] = ""; int len = read(fd[0], buf, sizeof buf - 1); if (len > 0) buf[len] = 0; close(fd[0]);
      int st; waitpid(pid, &st, 0);
      int pasa = WIFEXITED(st) && WEXITSTATUS(st) == 0; ok += pasa;
      printf("%s|%s|%s|%s|%s\n", P[i].id, P[i].modulo, P[i].nombre, pasa ? "PASA" : "FALLA", buf);
   }
   printf("TOTAL|%d de %d\n", ok, n);
   return ok == n ? 0 : 1;
}
