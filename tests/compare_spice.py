#!/usr/bin/env python3
"""Checks the real-time solver against ngspice on every reference circuit.
Usage: compare_spice.py <gcl_cli>.  Fails when any circuit is outside tolerance."""
import subprocess, sys, re, os, tempfile
import numpy as np
cli=sys.argv[1]; run=lambda *a: subprocess.run([cli,*map(str,a)],capture_output=True,text=True,check=True).stdout
bad=0; print(f"{'circuit':46s} {'DC max err':>11s} {'AC max err':>11s} {'waveform err':>12s} {'level':>8s}")
for line in run('list').splitlines():
    idx,cat,name=line.split('\t')
    if idx=="0" or "mains" in name or any(w in name for w in ("phaser",)): continue   # no DC start to compare: cold mains supply; free-running LFO
    f0=1000; pk=8.0 if cat=='Power amps' else 0.1; T=0.02
    sp=run('spice',idx).replace('{vpk}',str(pk)).replace('{freq}',str(f0)).replace('fl','fx')
    if 'UNSUPPORTED' in sp: print(f'{name:46s} (clocked chip or photocell: covered by the function tests instead)'); continue
    out=re.search(r'output: (n\d+)',sp).group(1)
    dc=np.array([l.split() for l in run('dc',idx).splitlines()],float)
    with tempfile.TemporaryDirectory() as d:
        nets=' '.join(f'v(n{int(i)})' for i in dc[:,0])
        deck=sp+f""".options reltol=1e-6 abstol=1e-13 vntol=1e-8 gmin=1e-15 method=trap itl1=1000 itl4=200
.control
set wr_singlescale
set numdgt=12
op
wrdata {d}/op {nets}
ac dec 10 20 20000
wrdata {d}/ac v({out})
tran 1u {T} 0 0.5u
linearize v({out})
wrdata {d}/tr v({out})
quit
.endc
.end
"""
        for tol in ('reltol=1e-6 abstol=1e-13 vntol=1e-8','reltol=1e-5 abstol=1e-9 vntol=1e-6'):   # ngspice can stall at the tight setting
            open(d+'/c.cir','w').write(deck.replace('reltol=1e-6 abstol=1e-13 vntol=1e-8',tol)); r=subprocess.run(['ngspice','-b',d+'/c.cir'],capture_output=True,text=True)
            try: tr=np.loadtxt(d+'/tr')
            except Exception: continue
            aborted='abort' in r.stdout+r.stderr
            if not aborted: break
        try: op=np.loadtxt(d+'/op').ravel()[1:]; ac=np.loadtxt(d+'/ac'); assert not aborted,'transient stopped early'
        except Exception as e: print(name,'ngspice failed:',r.stdout[-300:],r.stderr[-800:]); bad+=1; continue
    e_dc=np.max(np.abs(op-dc[:,1])); mine=np.array([l.split() for l in run('ac',idx).splitlines()],float); h=mine[:,1]+1j*mine[:,2]; s=ac[:,1]+1j*ac[:,2]; m=min(len(h),len(s))
    e_ac=np.max(np.abs(20*np.log10(np.abs(h[:m])/np.abs(s[:m]))))
    fs=768000; y=np.array(run('wave',idx,f0,pk,fs,T).split(),float); t=np.arange(1,len(y)+1)/fs; q=np.interp(t,tr[:,0],tr[:,1]); sel=t>T/2; q0=q-0
    ref=np.std(q[sel]); e_tr=np.sqrt(np.mean((y[sel]-q0[sel])**2))/ref
    ok=e_dc<0.05 and e_ac<0.05 and e_tr<0.01; bad+=not ok
    print(f"{name:46s} {e_dc*1e3:8.2f} mV {e_ac:8.4f} dB {e_tr*100:10.3f} % {ref:7.3g} V {'' if ok else '  <-- FAIL'}",flush=True)
sys.exit(1 if bad else 0)
