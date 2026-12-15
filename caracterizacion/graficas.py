import numpy as np, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager as fm
for f in ["LiberationSans-Regular.ttf","LiberationSans-Bold.ttf"]:
    fm.fontManager.addfont("/usr/share/fonts/truetype/liberation/"+f)
plt.rcParams.update({"font.family":"Liberation Sans","font.size":9,"axes.spines.top":False,"axes.spines.right":False,
  "axes.edgecolor":"#8a8580","axes.labelcolor":"#2b2724","xtick.color":"#5c5651","ytick.color":"#5c5651",
  "axes.grid":True,"grid.color":"#e6e2dd","grid.linewidth":0.6,"lines.linewidth":2,"savefig.dpi":200})
CAFE="#7a3e14"; GRIS="#a39d97"; OUT="./"
NOTA="Resultado de simulación (ngspice), no medición experimental"
def nota(ax):
    ax.figure.text(0.99,0.01,NOTA,ha="right",va="bottom",fontsize=7,color="#7d766f")

# ---- LM35 ----
d=np.loadtxt("lm35_dc.txt"); T=d[:,0]/0.01; V=d[:,1]
a=np.loadtxt("lm35_ac.txt"); f=a[:,0]; db=a[:,1]
fc=f[np.argmin(abs(db-(db[0]-3)))]
fig,ax=plt.subplots(1,2,figsize=(6.6,2.6))
ax[0].plot(T,V,color=CAFE); ax[0].set_xlabel("Temperatura del grano (°C)"); ax[0].set_ylabel("Voltaje en AN1 (V)")
ax[0].set_xlim(0,50); ax[0].set_ylim(0,5)
ax[0].annotate("4,60 V a 50 °C\n0,092 V/°C",xy=(50,V[-1]),xytext=(18,4.1),fontsize=8,arrowprops=dict(arrowstyle="-",color="#8a8580",lw=0.6))
ax[1].semilogx(f,db-db[0],color=CAFE); ax[1].set_xlabel("Frecuencia (Hz)"); ax[1].set_ylabel("Ganancia relativa (dB)")
ax[1].axvline(fc,color=GRIS,lw=0.8,ls="--"); ax[1].text(fc*1.3,-8,("fc ≈ %.1f Hz" % fc).replace(".",","),fontsize=8)
ax[1].axvline(60,color=GRIS,lw=0.8,ls=":"); ax[1].text(70,-30,"60 Hz",fontsize=8,color="#5c5651")
ax[1].set_ylim(-60,3); ax[1].set_xlim(0.1,1e5)
nota(ax[1]); fig.tight_layout(rect=(0,0.06,1,1)); fig.savefig(OUT+"sim_lm35.png"); plt.close()
print("lm35 slope",np.polyfit(T,V,1), "fc",fc, "att60", np.interp(60,f,db-db[0]))

# ---- Celda de carga ----
c=np.loadtxt("carga_dc.txt"); m=c[:,0]; Vm=c[:,1]
lin=m<500; p=np.polyfit(m[lin],Vm[lin],1)
msat=m[np.argmax(Vm>=4.1)]
fig,ax=plt.subplots(figsize=(4.2,2.6))
ax.plot(m,Vm,color=CAFE); ax.set_xlabel("Masa sobre la celda (g)"); ax.set_ylabel("Voltaje en AN2 (V)")
ax.axvspan(0,260,color="#f3ebe3",zorder=0); ax.text(15,3.3,"Zona de uso\n(celda + muestra)",fontsize=8,color="#5c5651")
ax.text(msat-20,4.25,f"Saturación del INA125P: {msat:.0f} g",fontsize=8,ha="right",color="#5c5651")
ax.set_xlim(0,600); ax.set_ylim(0,4.5); nota(ax); fig.tight_layout(rect=(0,0.06,1,1)); fig.savefig(OUT+"sim_carga.png"); plt.close()
print("carga slope mV/g",p[0]*1000,"sat",msat)

# ---- Celda capacitiva ----
r=[l.split() for l in open("cap_res.txt")]
C=np.array([float(x[0][:-1]) for x in r]); Vp=np.array([float(x[1]) for x in r])
G,VOFF=10.0,3.10
Vo=np.clip(G*(Vp-VOFF),0,5)
# Supuesto ilustrativo: eps_r 2.5 (8 %) a 5.0 (20 %), Cx = 3 pF parásitos + 1.81 pF x eps_r
H=np.linspace(8,20,25); eps=2.5+(H-8)*(2.5/12); Cx=3+1.81*eps
Vpk_H=np.interp(Cx,C,Vp); Vo_H=G*(Vpk_H-VOFF)
k=np.polyfit(Vo_H,H,1); res=H-np.polyval(k,Vo_H)
fig,ax=plt.subplots(1,2,figsize=(6.6,2.6))
ax[0].plot(C,Vp,color=GRIS,marker="o",ms=3.5,label="Detector de pico"); ax[0].plot(C,Vo,color=CAFE,marker="o",ms=3.5,label="AN0: 10 × (Vpk − 3,10 V)")
ax[0].set_xlabel("Capacitancia de la celda Cx (pF)"); ax[0].set_ylabel("Voltaje (V)"); ax[0].set_ylim(0,5); ax[0].legend(fontsize=7,frameon=False,loc="lower right")
ax[0].axvspan(Cx.min(),Cx.max(),color="#f3ebe3",zorder=0)
ax[1].plot(Vo_H,H,color=CAFE); ax[1].set_xlabel("Voltaje en AN0 (V)"); ax[1].set_ylabel("Humedad (% b.h.)")
ax[1].axhspan(10,12,color="#e7f1e3",zorder=0); ax[1].text(Vo_H.min()+0.05,10.4,"Rango comercial 10–12 %",fontsize=7,color="#3d5c33")
ax[1].text(0.02,0.95,"Supuesto: εr de 2,5 (8 %) a 5,0 (20 %)",transform=ax[1].transAxes,fontsize=7,va="top",color="#5c5651")
nota(ax[1]); fig.tight_layout(rect=(0,0.06,1,1)); fig.savefig(OUT+"sim_capacitiva.png"); plt.close()
print("Cx range",Cx.min(),Cx.max(),"Vo range",Vo_H.min(),Vo_H.max(),"fit a1 a0",k,"max resid",abs(res).max())

# ---- Filtro promedio movil (LM35) ----
rng=np.random.default_rng(7); n=600; t=np.arange(n)*0.01
real=np.where(t<3,25.0,25.0+1.5*(1-np.exp(-(t-3)/0.8)))
lsb=5/1023/0.092
raw=real+rng.normal(0,0.35,n); sp=rng.choice(n,10,replace=False); raw[sp]+=rng.choice([-1,1],10)*rng.uniform(2.5,4,10)
cnt=np.round(raw/lsb)
buf=list(cnt[:16]); s=sum(buf); idx=0; rej=0; out=[]
for i,x in enumerate(cnt):
    if i<16: out.append(np.mean(cnt[:i+1])*lsb); continue
    pr=s/16
    if abs(x-pr)>19:
        if rej<8: rej+=1; out.append(pr*lsb); continue
    else: rej=0
    s+=x-buf[idx]; buf[idx]=x; idx=(idx+1)%16; out.append(s/16*lsb)
out=np.array(out)
st_raw=np.std((cnt*lsb-real)[(t>0.5)&(t<3)]); st_f=np.std((out-real)[(t>0.5)&(t<3)])
fig,ax=plt.subplots(figsize=(6.6,2.6))
ax.plot(t,cnt*lsb,color=GRIS,lw=0.8,label="Lectura cruda del ADC (cada 10 ms)")
ax.plot(t,out,color=CAFE,lw=2,label="Promedio móvil de 16 + rechazo de picos")
ax.set_xlabel("Tiempo (s)"); ax.set_ylabel("Temperatura (°C)"); ax.set_xlim(0,6)
ax.legend(fontsize=7,frameon=False,loc="upper left",ncol=2)
ax.set_title(("Desviación en reposo: %.2f °C (cruda) → %.2f °C (filtrada)" % (st_raw,st_f)).replace(".",","),fontsize=8,loc="right",color="#2b2724")
ax.figure.text(0.99,0.01,"Señal simulada: 25 °C + ruido gaussiano (σ = 0,35 °C) + 10 picos; escalón de 1,5 °C en t = 3 s",ha="right",va="bottom",fontsize=7,color="#7d766f")
fig.tight_layout(rect=(0,0.06,1,1)); fig.savefig(OUT+"sim_filtro.png"); plt.close()
print("std raw",st_raw,"filt",st_f)

# ---- Interrupciones: linea de tiempo ----
fig,ax=plt.subplots(figsize=(6.6,2.0))
for i in range(4):
    ax.broken_barh([(i*10,0.27)],(2.6,0.8),color=CAFE)
ax.broken_barh([(13.2+1.04*j,0.06) for j in range(4)],(1.6,0.8),color="#4f6d7a")
ax.broken_barh([(26,0.2)],(0.6,0.8),color="#8a6d3b")
ax.set_yticks([3,2,1]); ax.set_yticklabels(["INT_TIMER1\n(≈270 µs)","INT_RDA\n(< 10 µs)","INT_RB\n(< 10 µs)"],fontsize=8)
ax.set_xlabel("Tiempo (ms)"); ax.set_xlim(0,40); ax.grid(axis="y",visible=False)
ax.text(0.5,3.55,"cada 10 ms",fontsize=7,color="#5c5651"); ax.text(13.2,2.55,"bytes del HC-05",fontsize=7,color="#5c5651"); ax.text(26.3,1.55,"tecla",fontsize=7,color="#5c5651")
ax.set_ylim(0.3,3.9); fig.tight_layout(rect=(0,0.06,1,1)); ax.figure.text(0.99,0.01,"Anchos a escala, estimados por conteo de ciclos (Tcy = 0,5 µs); TIMER1 = 2,7 % del procesador",ha="right",va="bottom",fontsize=7,color="#7d766f"); fig.savefig(OUT+"tiempos_isr.png"); plt.close()
