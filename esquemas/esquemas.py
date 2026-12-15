import schemdraw, schemdraw.elements as elm
schemdraw.config(font='Liberation Sans', fontsize=11, lw=1.1)

# ---------- LM35 ----------
with schemdraw.Drawing(file='esq_lm35.png', show=False, dpi=200) as d:
    lm = d.add(elm.Ic(pins=[elm.IcPin('+Vs', side='top', anchorname='vs'),
                            elm.IcPin('Vout', side='right', anchorname='vo'),
                            elm.IcPin('GND', side='bot', anchorname='g')],
                      edgepadW=1.4, edgepadH=0.8, label='LM35DZ'))
    d.add(elm.Line().at(lm.vs).up(0.5)); d.add(elm.Vdd().label('+5 V'))
    d.add(elm.Ground().at(lm.g))
    d.add(elm.Line().at(lm.vo).right(1.0)); d.add(elm.Dot())
    d.push()
    d.add(elm.Resistor().down(1.8).label('75 Ω', loc='bot'))
    d.add(elm.Capacitor().down(1.4).label('1 µF', loc='bot')); d.add(elm.Ground())
    d.pop()
    d.add(elm.Line().right(1.6))
    op = d.add(elm.Opamp(leads=True, flip=True).anchor('in2').label('U1B', loc='center', fontsize=9))
    d.add(elm.Line().at(op.in1).down(0.8)); nfb = d.here; d.add(elm.Dot())
    d.push(); d.add(elm.Resistor().down(1.6).label('Rg 10 kΩ', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Resistor().right().tox(op.out[0] + 0.6).label('Rf 82 kΩ', loc='bot'))
    d.add(elm.Line().toy(op.out))
    d.add(elm.Line().at(op.out).right(0.6)); d.add(elm.Dot())
    d.add(elm.Resistor().right(2.4).label('10 kΩ'))
    d.add(elm.Dot()); d.push(); d.add(elm.Capacitor().down(1.8).label('1 µF', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Line().right(1.0)); d.add(elm.Dot(open=True).label('AN1 (RA1)', loc='right'))
    d.add(elm.Label().at((lm.g[0] - 0.5, lm.g[1] - 2.6)).label(
        'G = 1 + 82 kΩ / 10 kΩ = 9,2      fc = 1 / (2π · 10 kΩ · 1 µF) ≈ 15,9 Hz', fontsize=10, halign='left'))

# ---------- Celda de carga + INA125P ----------
with schemdraw.Drawing(file='esq_carga.png', show=False, dpi=200) as d:
    br = d.add(elm.Ic(pins=[elm.IcPin('E+', side='top', anchorname='ep'),
                            elm.IcPin('S+', side='right', slot='2/2', anchorname='sp'),
                            elm.IcPin('S−', side='right', slot='1/2', anchorname='sn'),
                            elm.IcPin('E−', side='bot', anchorname='en')],
                      edgepadW=2.4, edgepadH=1.0, label='Celda de carga\n1 kg, 1 mV/V', lblloc='center'))
    d.add(elm.Line().at(br.ep).up(0.5)); d.add(elm.Vdd().label('+5 V'))
    d.add(elm.Ground().at(br.en))
    ina = d.add(elm.Ic(pins=[elm.IcPin('VIN+', side='left', slot='2/2', anchorname='ip'),
                             elm.IcPin('VIN−', side='left', slot='1/2', anchorname='in_'),
                             elm.IcPin('RG', side='bot', slot='1/3', anchorname='r1'),
                             elm.IcPin('RG', side='bot', slot='3/3', anchorname='r2'),
                             elm.IcPin('VO', side='right', anchorname='vo')],
                       edgepadW=3.4, edgepadH=1.0, label='INA125P')
                .right().anchor('ip').at((br.sp[0] + 3.0, br.sp[1])))
    d.add(elm.Line().at(br.sp).to(ina.ip))
    d.add(elm.Line().at(br.sn).to(ina.in_))
    d.add(elm.Line().at(ina.r1).down(0.8)); a = d.here
    d.add(elm.Line().at(ina.r2).down(0.8)); b = d.here
    d.add(elm.Resistor().at(a).to(b).label('RG 39 Ω', loc='bot'))
    d.add(elm.Line().at(ina.vo).right(1.0)); d.add(elm.Dot(open=True).label('AN2 (RA2)', loc='right'))
    d.add(elm.Label().at((br.en[0] - 1.6, br.en[1] - 1.8)).label(
        'G = 4 + 60 kΩ / RG = 1542      0,0077 V/g      0,635 g por cuenta del ADC', fontsize=10, halign='left'))

# ---------- Celda capacitiva ----------
with schemdraw.Drawing(file='esq_capacitiva.png', show=False, dpi=200) as d:
    d.add(elm.Dot(open=True).label('CCP1 (RC2)\n100 kHz, 50 %', loc='left'))
    d.add(elm.Capacitor(variable=True).right(2.4).label('Cx (celda)'))
    nd = d.here; d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor().down(1.8).label('Cref\n10 pF', loc='bot')); d.add(elm.Ground()); d.pop()
    d.push(); d.add(elm.Resistor().up(1.8).label('10 MΩ', loc='bot')); d.add(elm.Vdd().label('+5 V')); d.pop()
    d.add(elm.Line().right(2.4)); d.add(elm.Dot())
    d.push(); d.add(elm.Resistor().down(1.8).label('10 MΩ', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Line().right(1.0))
    ua = d.add(elm.Opamp(leads=True, flip=True).anchor('in2').label('U1A', loc='center', fontsize=9))
    d.add(elm.Line().at(ua.in1).down(0.8)); d.add(elm.Line().tox(ua.out[0] + 0.4)); d.add(elm.Line().toy(ua.out))
    d.add(elm.Line().at(ua.out).right(0.4)); d.add(elm.Dot())
    d.add(elm.Diode(schottky=True).right(1.8).label('BAT85'))
    d.add(elm.Dot())
    d.push(); d.add(elm.Capacitor().down(1.8).label('100 nF', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Line().right(1.6)); d.add(elm.Dot())
    d.push(); d.add(elm.Resistor().down(1.8).label('1 MΩ', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Resistor().right(2.2).label('10 kΩ', loc='bot'))
    d.add(elm.Dot())
    d.push(); d.add(elm.Resistor().down(1.8).label('100 kΩ', loc='bot')); d.add(elm.Ground()); d.pop()
    d.add(elm.Line().right(0.8))
    uc = d.add(elm.Opamp(leads=True, flip=True).anchor('in2').label('U1C', loc='center', fontsize=9))
    # Entrada inversora (abajo con flip): Voff y realimentación
    d.add(elm.Line().at(uc.in1).down(2.6)); nm = d.here; d.add(elm.Dot())
    d.push()
    d.add(elm.Resistor().right().tox(uc.out[0] + 0.6).label('100 kΩ', loc='bot'))
    d.add(elm.Line().toy(uc.out))
    d.pop()
    d.add(elm.Resistor().left(3.0).label('10 kΩ', loc='bot'))
    d.add(elm.Dot(open=True).label('Voff = 3,10 V\n(trimmer + U1D)', loc='left'))
    d.add(elm.Line().at(uc.out).right(1.2)); d.add(elm.Dot(open=True).label('AN0 (RA0)', loc='right'))
    d.add(elm.Label().at((nd[0] - 2.4, nd[1] - 5.6)).label(
        'V(AN0) = (100 kΩ / 10 kΩ) · (Vpk − Voff) = 10 · (Vpk − 3,10 V)      U1A, U1B, U1C y U1D son las cuatro secciones del MCP6024',
        fontsize=10, halign='left'))
print('ok')
