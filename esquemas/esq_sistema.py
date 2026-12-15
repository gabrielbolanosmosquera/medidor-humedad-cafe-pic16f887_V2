"""Hojas del esquemático que completan el circuito: alimentación, núcleo del PIC,
interfaz (LCD y teclado) y actuadores / Bluetooth."""
import schemdraw, schemdraw.elements as elm
schemdraw.config(font='Liberation Sans', fontsize=11, lw=1.1)

def pin(n, side, a, slot=None):
    return elm.IcPin(n, side=side, anchorname=a, slot=slot)

# =====================================================================
# 1. Alimentación
# =====================================================================
with schemdraw.Drawing(file='esq_alimentacion.png', show=False, dpi=200) as d:
    bms = d.add(elm.Ic(pins=[pin('B+', 'left', 'bp', '3/3'), pin('BM', 'left', 'bm', '2/3'), pin('B−', 'left', 'bn', '1/3'),
                             pin('P+', 'right', 'pp', '2/2'), pin('P−', 'right', 'pn', '1/2'), pin('IN 5 V', 'top', 'usb')],
                        edgepadW=1.4, edgepadH=0.8, pinspacing=2.2, label='Módulo cargador\n2S con BMS', lblloc='center', lblsize=10).right())
    xb = bms.bp[0] - 2.4
    for pa in ('bp', 'bm', 'bn'):
        d.add(elm.Line().at(getattr(bms, pa)).tox(xb))
    d.add(elm.BatteryCell().endpoints((xb, bms.bm[1]), (xb, bms.bp[1])).reverse().label('18650\n3,7 V', loc='bot'))
    d.add(elm.BatteryCell().endpoints((xb, bms.bn[1]), (xb, bms.bm[1])).reverse().label('18650\n3,7 V', loc='bot'))
    d.add(elm.Line().at((xb, bms.bn[1])).down(0.6)); d.add(elm.Ground())
    d.add(elm.Line().at(bms.usb).up(0.6)); d.add(elm.Dot(open=True).label('USB-C 5 V (carga)', loc='top'))
    d.add(elm.Line().at(bms.pn).right(0.8)); d.add(elm.Ground())
    d.add(elm.Line().at(bms.pp).right(0.8))
    d.add(elm.Switch().right(1.8).label('SW1', loc='bot'))
    d.add(elm.Line().right(0.8)); vb = d.here; d.add(elm.Dot())
    d.add(elm.Label().at((vb[0], vb[1] + 0.5)).label('VBAT 6,0–8,4 V', fontsize=10))
    d.push()
    d.add(elm.Resistor().down(2.2).label('100 kΩ', loc='bot'))
    d.add(elm.Dot())
    d.push(); d.add(elm.Line().right(1.6)); d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor().down(2.0).label('100 nF', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Line().right(1.0)); d.add(elm.Dot(open=True).label('AN3 (RA3)', loc='right')); d.pop()
    d.add(elm.Resistor().down(2.0).label('47 kΩ', loc='bot')); d.add(elm.Ground())
    d.pop()
    d.add(elm.Line().right(1.6)); d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor().up(1.6).label('0,47 µF', loc='bot')); d.add(elm.Ground().up()); d.pop()
    d.add(elm.Line().right(1.2))
    reg = d.add(elm.Ic(pins=[pin('IN', 'left', 'i'), pin('GND', 'bot', 'g'), pin('OUT', 'right', 'o')],
                       edgepadW=1.6, edgepadH=0.8, label='LM2940CT-5.0', lblloc='top').right().anchor('i'))
    d.add(elm.Ground().at(reg.g))
    d.add(elm.Line().at(reg.o).right(1.2)); d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor(polar=True).up(1.6).label('22 µF', loc='bot')); d.add(elm.Ground().up()); d.pop()
    d.add(elm.Line().right(2.2)); d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor().up(1.6).label('100 nF', loc='bot')); d.add(elm.Ground().up()); d.pop()
    d.add(elm.Line().right(1.0)); d.add(elm.Dot(open=True).label('+5 V', loc='right'))
    d.add(elm.Label().at((xb - 0.4, bms.bn[1] - 2.6)).label(
        'AN3 = VBAT · 47 / 147 = VBAT / 3,128  (8,4 V → 2,69 V; 6,0 V → 1,92 V).   '
        'El BMS protege contra sobrecarga, sobredescarga y cortocircuito.', fontsize=10, halign='left'))

# =====================================================================
# 2. Núcleo del PIC, programación y referencia Voff
# =====================================================================
with schemdraw.Drawing(file='esq_nucleo.png', show=False, dpi=200) as d:
    pic = d.add(elm.Ic(pins=[pin('MCLR (1)', 'left', 'mclr'), pin('VDD (11, 32)', 'top', 'vdd'),
                             pin('VSS (12, 31)', 'bot', 'vss'),
                             pin('RB6/PGC (39)', 'right', 'pgc', '2/2'), pin('RB7/PGD (40)', 'right', 'pgd', '1/2')],
                       edgepadW=4.6, edgepadH=1.6, pinspacing=1.4, label='PIC16F887\nINTOSC 8 MHz', lblloc='center', lblsize=11).right())
    d.add(elm.Line().at(pic.mclr).left(1.4)); d.add(elm.Dot())
    d.push(); d.add(elm.Resistor().up(2.0).label('10 kΩ', loc='bot')); d.add(elm.Vdd().label('+5 V')); d.pop()
    d.add(elm.Line().left(1.6)); d.add(elm.Button().down(2.0).label('RESET', loc='bot')); d.add(elm.Ground())
    d.add(elm.Line().at(pic.vdd).up(1.0)); d.add(elm.Dot())
    d.push(); d.add(elm.Vdd().label('+5 V')); d.pop()
    d.add(elm.Line().right(2.0)); d.add(elm.Capacitor().down(1.6).label('2 × 100 nF, uno junto\na cada par VDD/VSS', loc='bot'))
    d.add(elm.Ground())
    d.add(elm.Ground().at(pic.vss))
    # ICSP
    d.add(elm.Line().at(pic.pgc).right(1.2)); d.add(elm.Label().label('ICSP-5 (PGC) · teclado fila 3', loc='right', halign='left'))
    d.add(elm.Line().at(pic.pgd).right(1.2)); d.add(elm.Label().label('ICSP-4 (PGD) · teclado fila 4', loc='right', halign='left'))
    # Referencia Voff con U1D
    base = (pic.mclr[0] - 2.0, pic.vss[1] - 2.0)
    d.add(elm.Vdd().at(base).label('+5 V'))
    d.add(elm.Potentiometer().down(2.6).at(base).label('10 kΩ\nmultivuelta', loc='top'))
    pot = d.elements[-1]
    d.add(elm.Ground())
    d.add(elm.Line().at(pot.tap).right(1.4)); d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor().down(1.6).label('100 nF', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Line().right(1.0))
    ud = d.add(elm.Opamp(leads=True, flip=True).anchor('in2').label('U1D', loc='center', fontsize=9))
    d.add(elm.Line().at(ud.in1).down(0.8)); d.add(elm.Line().tox(ud.out[0] + 0.4)); d.add(elm.Line().toy(ud.out))
    d.add(elm.Line().at(ud.out).right(1.0)); d.add(elm.Dot(open=True).label('Voff = 3,10 V\n(a U1C, hoja de la celda capacitiva)', loc='right'))
    d.add(elm.Label().at((base[0] - 1.0, base[1] - 4.4)).label(
        'MCP6024: pin 4 a +5 V y pin 11 a GND, con 100 nF entre ambos junto al integrado. '
        'ICSP: 1 MCLR, 2 VDD, 3 VSS, 4 PGD, 5 PGC (no pulsar teclas al programar).', fontsize=10, halign='left'))

# =====================================================================
# 3. LCD 16x2 y teclado 4x4
# =====================================================================
with schemdraw.Drawing(file='esq_interfaz.png', show=False, dpi=200) as d:
    lp = [('VSS 1', 'vss'), ('VDD 2', 'vdd'), ('V0 3', 'v0'), ('RS 4', 'rs'), ('RW 5', 'rw'), ('E 6', 'e'),
          ('D4 11', 'd4'), ('D5 12', 'd5'), ('D6 13', 'd6'), ('D7 14', 'd7'), ('A 15', 'a'), ('K 16', 'k')]
    n = len(lp)
    lcd = d.add(elm.Ic(pins=[pin(t, 'left', a, '%d/%d' % (n - i, n)) for i, (t, a) in enumerate(lp)],
                       edgepadW=2.6, edgepadH=0.6, pinspacing=0.75, label='LCD 16×2\nHD44780', lblloc='center', lblsize=11))
    def izq(a, txt, largo=2.2):
        d.add(elm.Line().at(getattr(lcd, a)).left(largo)); d.add(elm.Dot(open=True).label(txt, loc='left'))
    d.add(elm.Line().at(lcd.vss).left(0.8)); d.add(elm.Ground().left())
    izq('vdd', '+5 V', 0.8)
    for a, t in [('rs', 'RD1'), ('rw', 'RD2'), ('e', 'RD0'), ('d4', 'RD4'), ('d5', 'RD5'), ('d6', 'RD6'), ('d7', 'RD7')]:
        izq(a, t)
    # Contraste
    px = lcd.v0[0] - 3.4
    d.add(elm.Line().at(lcd.v0).tox(px))
    pot = d.add(elm.Potentiometer().down().anchor('tap').at((px, lcd.v0[1])).label('10 kΩ\ncontraste', loc='top'))
    d.add(elm.Vdd().at(pot.start).label('+5 V')); d.add(elm.Ground().at(pot.end))
    # Retroiluminación: el transistor conmuta el cátodo
    d.add(elm.Line().at(lcd.a).left(0.8)); d.add(elm.Dot(open=True).label('+5 V', loc='left'))
    d.add(elm.Line().at(lcd.k).left(1.4)); d.add(elm.Line().down(0.6))
    q = d.add(elm.BjtNpn(circle=True).right().anchor('collector').label('Q1 2N2222A', loc='right'))
    d.add(elm.Ground().at(q.emitter))
    d.add(elm.Line().at(q.base).left(0.4)); d.add(elm.Resistor().left(2.2).label('1 kΩ'))
    d.add(elm.Dot(open=True).label('RC1/CCP2 (PWM 80 %)', loc='left'))

    # Teclado
    kx, ky = lcd.d7[0] + 9.0, lcd.vdd[1] + 0.4
    keys = ['123A', '456B', '789C', '*0#D']
    s = 1.1
    for r in range(4):
        for c in range(4):
            x, y = kx + c * s, ky - r * s
            d.add(elm.Label().at((x, y)).label(keys[r][c], fontsize=12))
    # marco
    d.add(elm.Line().at((kx - 0.6, ky + 0.6)).to((kx + 3 * s + 0.6, ky + 0.6)))
    d.add(elm.Line().to((kx + 3 * s + 0.6, ky - 3 * s - 0.6)))
    d.add(elm.Line().to((kx - 0.6, ky - 3 * s - 0.6)))
    d.add(elm.Line().to((kx - 0.6, ky + 0.6)))
    d.add(elm.Label().at((kx + 1.5 * s, ky + 1.0)).label('Teclado matricial 4×4', fontsize=11))
    for c in range(4):
        x = kx + c * s
        d.add(elm.Line().at((x, ky - 3 * s - 0.6)).down(1.2 + 0.0))
        d.add(elm.Dot(open=True).label('RB%d' % c, loc='bot'))
    for r in range(4):
        y = ky - r * s
        d.add(elm.Line().at((kx + 3 * s + 0.6, y)).right(1.2))
        d.add(elm.Dot(open=True).label('RB%d' % (4 + r), loc='right'))
    d.add(elm.Label().at((kx - 0.6, ky - 3 * s - 2.9)).label(
        'Columnas RB0–RB3: salidas (barrido)\nFilas RB4–RB7: entradas con pull-up interno\n(WPUB = 0xF0) e interrupción por cambio (IOCB = 0xF0)',
        fontsize=10, halign='left', valign='top'))

# =====================================================================
# 4. Actuadores y Bluetooth
# =====================================================================
with schemdraw.Drawing(file='esq_actuadores.png', show=False, dpi=200) as d:
    # Semáforo
    x0 = 0
    for i, (pinn, col) in enumerate([('RE0', 'rojo'), ('RE1', 'amarillo'), ('RE2', 'verde')]):
        x = x0 + i * 2.6
        d.add(elm.Dot(open=True).at((x, 0)).label(pinn, loc='top'))
        d.add(elm.Resistor().down(2.0).label('330 Ω', loc='bot'))
        d.add(elm.LED().down(1.8).label('LED\n' + col, loc='bot'))
        d.add(elm.Ground())
    d.add(elm.Label().at((x0 - 0.4, -6.2)).label('≈ 9 mA por LED (5 mA si el LED es de 3 V)', fontsize=10, halign='left'))
    # Buzzer
    bx = 12.0
    d.add(elm.Vdd().at((bx, 1.6)).label('+5 V'))
    d.add(elm.Line().at((bx, 1.6)).down(0.4)); top = d.here; d.add(elm.Dot())
    d.add(elm.ResistorIEC().down(1.8).label('BZ1\nbuzzer\nactivo 5 V', loc='top'))
    bot = d.here; d.add(elm.Dot())
    d.add(elm.Line().at(top).right(1.6)); d.add(elm.Diode().down(1.8).reverse().label('1N4148', loc='bot'))
    d.add(elm.Line().to(bot))
    d.add(elm.Line().at(bot).down(0.6))
    q = d.add(elm.BjtNpn(circle=True).right().anchor('collector').label('Q2 2N2222A', loc='right'))
    d.add(elm.Ground().at(q.emitter))
    d.add(elm.Line().at(q.base).left(0.4)); d.add(elm.Resistor().left(2.0).label('1 kΩ'))
    d.add(elm.Dot(open=True).label('RC0', loc='left'))
    # HC-05
    hx = 20.0
    hc = d.add(elm.Ic(pins=[pin('VCC', 'left', 'vcc', '4/4'), pin('GND', 'left', 'gnd', '3/4'),
                            pin('TXD', 'left', 'tx', '2/4'), pin('RXD', 'left', 'rx', '1/4'),
                            pin('STATE', 'right', 'st', '2/2'), pin('EN', 'right', 'en', '1/2')],
                       edgepadW=2.0, edgepadH=0.8, pinspacing=1.1, label='HC-05\n(módulo con\nregulador 3,3 V)', lblloc='center', lblsize=10)
               .right().at((hx, 0.6)).anchor('vcc'))
    d.add(elm.Line().at(hc.vcc).left(1.0)); d.add(elm.Dot(open=True).label('+5 V', loc='left'))
    d.add(elm.Line().at(hc.gnd).left(0.6)); d.add(elm.Ground().left())
    d.add(elm.Line().at(hc.tx).left(3.6)); d.add(elm.Dot(open=True).label('RC7/RX', loc='left'))
    d.add(elm.Line().at(hc.rx).left(1.2)); n1 = d.here; d.add(elm.Dot())
    d.push(); d.add(elm.Resistor().down(1.8).label('2 kΩ', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Resistor().left(2.4).label('1 kΩ'))
    d.add(elm.Dot(open=True).label('RC6/TX', loc='left'))
    d.add(elm.Label().at((hc.st[0] + 0.3, hc.st[1])).label('sin conectar', fontsize=9, halign='left'))
    d.add(elm.Label().at((hc.en[0] + 0.3, hc.en[1])).label('sin conectar', fontsize=9, halign='left'))
    d.add(elm.Label().at((hx - 4.0, -6.2)).label('RXD del HC-05 = 5 V · 2 / 3 = 3,33 V      9600 bit/s, 8N1', fontsize=10, halign='left'))
print('ok')
