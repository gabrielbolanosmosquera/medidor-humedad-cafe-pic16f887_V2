import schemdraw, schemdraw.elements as elm
schemdraw.config(font='Liberation Sans', fontsize=10, lw=1.1)
L=[('1','MCLR','Reset: 10 kΩ a +5 V + pulsador'),('2','RA0/AN0','Celda capacitiva (U1C)'),('3','RA1/AN1','LM35 acondicionado (U1B)'),
   ('4','RA2/AN2','INA125P (celda de carga)'),('5','RA3/AN3','Batería: divisor 100 k / 47 k'),('8','RE0','LED rojo + 330 Ω'),
   ('9','RE1','LED amarillo + 330 Ω'),('10','RE2','LED verde + 330 Ω'),('15','RC0','Buzzer (2N2222A, 1 kΩ)'),
   ('16','RC1/CCP2','Retroiluminación LCD (2N2222A)'),('17','RC2/CCP1','Excitación de Cx (100 kHz)'),('11, 32','VDD','+5 V, 100 nF'),('12, 31','VSS','GND')]
R=[('19','RD0','LCD E'),('20','RD1','LCD RS'),('21','RD2','LCD RW'),('27','RD4','LCD D4'),('28','RD5','LCD D5'),('29','RD6','LCD D6'),('30','RD7','LCD D7'),
   ('25','RC6/TX','HC-05 RXD (divisor 1 k / 2 k)'),('26','RC7/RX','HC-05 TXD'),('33','RB0','Teclado columna 1'),('34','RB1','Teclado columna 2'),
   ('35','RB2','Teclado columna 3'),('36','RB3','Teclado columna 4'),('37','RB4','Teclado fila 1 (IOC)'),('38','RB5','Teclado fila 2 (IOC)'),
   ('39','RB6','Teclado fila 3 (IOC)'),('40','RB7','Teclado fila 4 (IOC)')]
pins=[elm.IcPin(n,pin=p,side='left',anchorname='L%d'%i) for i,(p,n,_) in enumerate(L)]
pins+=[elm.IcPin(n,pin=p,side='right',anchorname='R%d'%i) for i,(p,n,_) in enumerate(R)]
with schemdraw.Drawing(file='esq_pic.png', show=False, dpi=200) as d:
    ic=d.add(elm.Ic(pins=pins, pinspacing=0.75, edgepadW=1.0, edgepadH=0.6, leadlen=0.6, label='PIC16F887 (DIP-40) · oscilador interno 8 MHz', lblloc='top', lblofst=0.2, lblsize=12))
    for i,(_,_,t) in enumerate(L):
        a=getattr(ic,'L%d'%i); d.add(elm.Line().at(a).left(0.6)); d.add(elm.Label().label(t,loc='left',halign='right'))
    for i,(_,_,t) in enumerate(R):
        a=getattr(ic,'R%d'%i); d.add(elm.Line().at(a).right(0.6)); d.add(elm.Label().label(t,loc='right',halign='left'))
print('ok')
