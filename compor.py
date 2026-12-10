#!/usr/bin/env python3
"""Compoe as 3 faixas e gera musica_dados.h (notas) para o motor musica.c.
uso: python3 compor.py [ganho0 ganho1 ganho2 ganho3]"""
import sys
SENO,TRI,PLUCK,QUAD,PAD,SINO,BUMBO,CHIM=range(8)
ECO=0x80

class Faixa:
    def __init__(s,bpm,compassos):
        s.bpm=bpm; s.B=60.0/bpm; s.ev=[]; s.passos=compassos*8
    def add(s,beat,nota,tipo,vol,att_s,dec_s,eco=False):
        passo=int(round(beat*2)); assert abs(passo-beat*2)<1e-6 and passo<s.passos,(beat,passo)
        s.ev.append((passo,nota,tipo|(ECO if eco else 0),int(round(vol*10000)),int(round(att_s*1000)),int(round(dec_s*1000))))

# ---------- faixa 1: calma (La menor, 96 bpm, 16 compassos) ----------
def faixa1():
    f=Faixa(96,16); B=f.B
    chords=[(45,[57,60,64]),(41,[53,57,60]),(48,[60,64,67]),(43,[55,59,62])]
    melA=[[(76,0,1.5),(74,1.5,.5),(72,2,2),(69,4,1),(72,5,1),(76,6,2)],
     [(72,0,1),(72,1,1),(77,2,2),(76,4,1.5),(72,5.5,.5),(69,6,2)],
     [(76,0,2),(79,2,1),(76,3,1),(74,4,1),(72,5,1),(67,6,2)],
     [(74,0,1.5),(71,1.5,.5),(67,2,2),(71,4,1),(74,5,1),(76,6,1),(74,7,1)]]
    melB=[[(76,0,1),(79,1,1),(81,2,2),(79,4,1),(76,5,1),(72,6,2)],
     [(81,0,1),(79,1,1),(77,2,2),(76,4,1),(77,5,1),(69,6,2)],
     [(79,0,1.5),(76,1.5,.5),(72,2,2),(76,4,1),(79,5,1),(84,6,2)],
     [(74,0,1),(71,1,1),(67,2,1),(69,3,1),(71,4,2),(74,6,2)]]
    for sec in range(2):
        for c in range(4):
            root,tones=chords[c]; base=(sec*8+c*2)*4
            for bar in range(2):
                o=base+bar*4
                for bt in [0,1.5,2,3.5]: f.add(o+bt,root,TRI,0.30,0.01,0.5)
                if sec==1: f.add(o+3,root+12,TRI,0.12,0.01,0.3)
            for t in tones: f.add(base,t,PAD,0.07,0.4,8*B)
            seq=[tones[0]+12,tones[1]+12,tones[2]+12,tones[1]+24,tones[2]+12,tones[1]+12]
            for k in range(16):
                f.add(base+k*0.5,seq[k%6]+(12 if k%8==7 else 0),TRI,0.045 if sec==0 else 0.06,0.01,0.25,eco=True)
            for (m,s0,d) in (melA if sec==0 else melB)[c]:
                f.add(base+s0,m,SENO,0.16,0.02,d*B*0.9+0.2,eco=True)
    return f

# ---------- faixa 2: animada (Sol maior, 116 bpm, 24 compassos) ----------
def faixa2():
    f=Faixa(116,24); B=f.B
    chords=[(43,[55,59,62]),(38,[54,57,62]),(40,[55,59,64]),(48,[60,64,67])]
    A=[[(71,0,1),(74,1,1),(79,2,1.5),(76,3.5,.5),(74,4,2),(71,6,2)],
     [(69,0,1),(74,1,1),(78,2,2),(76,4,1),(74,5,1),(69,6,2)],
     [(67,0,1),(71,1,1),(76,2,2),(74,4,1.5),(71,5.5,.5),(67,6,2)],
     [(76,0,1),(79,1,1),(76,2,1),(74,3,1),(72,4,2),(74,6,2)]]
    Bs=[[(74,0,1),(79,1,1),(83,2,2),(81,4,1),(79,5,1),(74,6,2)],
     [(78,0,1),(81,1,1),(86,2,2),(81,4,1),(78,5,1),(74,6,2)],
     [(76,0,1),(79,1,1),(83,2,2),(79,4,1.5),(76,5.5,.5),(71,6,2)],
     [(79,0,1),(76,1,1),(72,2,1),(76,3,1),(79,4,2),(74,6,2)]]
    Cs=[[(79,0,.5),(83,.5,.5),(81,1,1),(79,2,1),(74,3,1),(71,4,2),(67,6,2)],
     [(78,0,1),(76,1,1),(74,2,2),(69,4,1),(74,5,1),(78,6,2)],
     [(83,0,1.5),(79,1.5,.5),(76,2,2),(74,4,1),(76,5,1),(79,6,2)],
     [(76,0,1),(79,1,1),(84,2,2),(83,4,1),(81,5,1),(79,6,2)]]
    for si,sec in enumerate([A,Bs,Cs]):
        for c in range(4):
            root,tones=chords[c]; base=(si*8+c*2)*4
            for bar in range(2):
                o=base+bar*4
                for bt,oc in [(0,0),(1,0),(1.5,12),(2,0),(3,0),(3.5,12)]:
                    f.add(o+bt,root+oc,TRI,0.28,0.01,0.25)
                for k in range(4):
                    f.add(o+k,0,BUMBO,0.30 if si>0 else 0.24,0,0)
                    f.add(o+k+.5,0,CHIM,0.035,0,0)
            for t in tones: f.add(base,t,PAD,0.05,0.3,8*B)
            seq=[tones[0]+12,tones[2]+12,tones[1]+12,tones[2]+12]
            for k in range(16):
                f.add(base+k*0.5,seq[k%4]+(12 if k%8>=6 else 0),PLUCK,0.05,0.008,0.2,eco=True)
            for (m,s0,d) in sec[c]:
                f.add(base+s0,m,QUAD if si==2 else PLUCK,0.15,0.012,d*B*0.8+0.15,eco=True)
    return f

# ---------- faixa 3: misteriosa (Re menor, 92 bpm, 24 compassos, sinos) ----------
def faixa3():
    f=Faixa(92,24); B=f.B
    chords=[(38,[50,53,57]),(46,[53,58,62]),(43,[50,55,58]),(45,[57,61,64])]
    A=[[(69,0,2),(74,2,1),(77,3,1),(76,4,2),(74,6,2)],
       [(74,0,2),(77,2,2),(74,4,1),(72,5,1),(70,6,2)],
       [(70,0,2),(74,2,1),(79,3,1),(77,4,2),(74,6,2)],
       [(76,0,2),(73,2,1),(76,3,1),(69,4,2),(73,6,2)]]
    Bs=[[(74,0,1),(77,1,1),(81,2,2),(79,4,1),(77,5,1),(76,6,2)],
        [(77,0,1),(81,1,1),(82,2,2),(81,4,1),(77,5,1),(74,6,2)],
        [(79,0,1),(82,1,1),(86,2,2),(84,4,1),(82,5,1),(79,6,2)],
        [(81,0,1),(76,1,1),(85,2,2),(81,4,2),(76,6,2)]]
    Cs=[[(81,0,.5),(81,.5,.5),(77,1,1),(74,2,1),(76,3,1),(77,4,1),(81,5,1),(86,6,2)],
        [(86,0,1),(84,1,1),(82,2,2),(81,4,1),(77,5,1),(74,6,2)],
        [(79,0,1),(82,1,1),(86,2,1),(82,3,1),(79,4,2),(77,6,1),(74,7,1)],
        [(76,0,1),(81,1,1),(85,2,1),(81,3,1),(88,4,2),(85,6,1),(81,7,1)]]
    for si,sec in enumerate([A,Bs,Cs]):
        for c in range(4):
            root,tones=chords[c]; base=(si*8+c*2)*4
            for bar in range(2):
                o=base+bar*4
                for bt,oc in [(0,0),(2,0),(3.5,12)]: f.add(o+bt,root+oc,TRI,0.26,0.01,0.6)
                if si==1:
                    for k in (0,2): f.add(o+k,0,BUMBO,0.20,0,0)
                if si==2:
                    for k in range(4):
                        f.add(o+k,0,BUMBO,0.26,0,0)
                        f.add(o+k+.5,0,CHIM,0.03,0,0)
                seq=[tones[0]+12,tones[2]+12,tones[1]+24,tones[2]+12,tones[0]+24]
                for i,bt in enumerate([0,1,2,2.5,3.5]):
                    f.add(o+bt,seq[i],SINO,0.045,0.005,0.45,eco=True)
            for t in tones: f.add(base,t,PAD,0.06,0.5,8*B)
            for (m,s0,d) in sec[c]:
                if si==0: f.add(base+s0,m,SENO,0.15,0.025,d*B*0.9+0.3,eco=True)
                elif si==1: f.add(base+s0,m,SINO,0.11,0.005,d*B*0.9+0.5,eco=True)
                else: f.add(base+s0,m,PLUCK,0.15,0.012,d*B*0.8+0.15,eco=True)
    return f


# ---------- faixa 4: relaxante (Do maior, 68 bpm, 16 compassos, sem bateria) ----------
def faixa4():
    f=Faixa(68,16); B=f.B
    chords=[(41,[53,57,60,64]),(40,[52,55,59,62]),(38,[50,53,57,60]),(36,[48,52,55,59])]   # Fa7M Mi7 Re7 Do7M
    A=[[(76,0,3),(72,3,1),(69,4,4)],
       [(79,0,2),(76,2,2),(74,4,2),(71,6,2)],
       [(77,0,3),(74,3,1),(72,4,2),(69,6,2)],
       [(76,0,2),(79,2,2),(76,4,2),(72,6,2)]]
    Bs=[[(81,0,4),(79,4,2),(77,6,2)],
        [(79,0,3),(76,3,1),(74,4,4)],
        [(77,0,2),(81,2,2),(77,4,2),(74,6,2)],
        [(76,0,4),(72,4,2),(67,6,2)]]
    for si,sec in enumerate([A,Bs]):
        for c in range(4):
            root,tones=chords[c]; base=(si*8+c*2)*4
            for bar in range(2):
                o=base+bar*4
                f.add(o,root,TRI,0.22,0.05,2.6)
                f.add(o+2,root+7,TRI,0.07,0.05,1.6)
                order=[0,1,2,3] if bar==0 else [3,2,1,0]
                for k in range(4):
                    f.add(o+k,tones[order[k]]+12,SINO,0.04,0.01,0.9,eco=True)
            for t in tones: f.add(base,t,PAD,0.055,0.8,8*B)
            for (m,s0,d) in sec[c]:
                f.add(base+s0,m,SENO,0.13,0.08,d*B*0.95+0.6,eco=True)
    return f

faixas=[faixa4(),faixa1(),faixa2(),faixa3()]      # a relaxante abre a rotacao
ganhos=[float(x) for x in sys.argv[1:5]] if len(sys.argv)>=5 else [1,1,1,1]
out=["/* gerado por compor.py - nao edite a mao */"]
for i,f in enumerate(faixas):
    f.ev.sort(key=lambda e:e[0])
    out.append(f"static const Ev F{i}[] = {{")
    for e in f.ev: out.append("  {%d,%d,%d,%d,%d,%d},"%e)
    out.append("};")
out.append("static const Faixa FAIXAS[] = {")
for i,f in enumerate(faixas):
    out.append("  { F%d, %d, %d, %.1ff, %.4ff },"%(i,len(f.ev),f.passos,f.bpm,ganhos[i]))
out.append("};")
open('musica_dados.h','w').write("\n".join(out)+"\n")
print([ (len(f.ev),f.passos) for f in faixas], ganhos)
