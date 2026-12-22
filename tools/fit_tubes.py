#!/usr/bin/env python3
"""Fits the tube model parameters in core/Models.cpp to published datasheet
operating points. Prints C++ table rows and the residual at every point.

Triode  (Koren):  E1 = Vp/kp ln(1+exp(kp(1/mu+Vg/sqrt(kvb+Vp^2)))),  Ip = 2 E1^x/kg1
Pentode (Koren, plus finite plate resistance):
                  E1 = Vs/kp ln(1+exp(kp(1/mu+Vg/Vs)))
                  Ip = 2 E1^x/kg1 atan(Vp/kvb) (1+lam Vp)
                  Is = 2 E1^x/kg2 (1 + 3 exp(-Vp/(0.12 Vs)))
"""
import numpy as np
from scipy.optimize import least_squares
def tri(p,vp,vg):
    mu,x,kg,kp,kvb=p; e=vp/kp*np.logaddexp(0,kp*(1/mu+vg/np.sqrt(kvb+vp*vp)))
    return 2*e**x/kg
def pen(p,vp,vs,vg):
    mu,x,kg,kg2,kp,kvb,lam=p; e=vs/kp*np.logaddexp(0,kp*(1/mu+vg/vs)); b=2*e**x
    return b/kg*np.arctan(vp/kvb)*(1+lam*vp), b/kg2*(1+3*np.exp(-vp/(0.12*vs)))
# name: [(Vp, Vg, Ip mA, gm mA/V, rp kOhm)]
T={ '12AX7':[(250,-2,1.2,1.6,62.5),(100,-1,.5,1.25,80)],
 '12AT7':[(250,-2,10,5.5,10.9),(100,-1,3.7,4.0,15)],
 '12AU7':[(250,-8.5,10.5,2.2,7.7),(100,0,11.8,3.1,6.25)],
 '5751':[(250,-3,1.0,1.2,58),(100,-1,.8,1.2,58)],
 '12AY7':[(250,-4,3.0,1.75,22.8)],
 '6SN7':[(250,-8,9,2.6,7.7),(90,0,10,3.0,6.7)],
 '6SL7':[(250,-2,2.3,1.6,44)]}
# name: [(Vp, Vs, Vg, Ip mA, Is mA, gm mA/V, rp kOhm)]
P={ 'EL34':[(250,265,-13.5,100,14.9,11,15)],
 'EL84':[(250,250,-7.3,48,5.5,11.3,38)],
 '6L6':[(250,250,-14,72,5,6.0,22.5),(350,250,-18,54,2.5,5.2,33)],
 '5881':[(250,250,-14,75,4.3,6.1,30),(350,250,-18,53,2.5,5.2,48)],
 '6V6':[(250,250,-12.5,45,4.5,4.1,50),(315,225,-13,34,2.2,3.75,80)],
 'KT66':[(250,250,-15,85,6.3,7.0,22.5)],
 'KT77':[(250,250,-13.5,140,10,11.5,23)],
 'KT88':[(250,250,-15,140,3,11.5,12)],
 '6550':[(250,250,-14,140,12,11,12)]}
def d(f,x,h): return (f(x+h)-f(x-h))/(2*h)
for n,pts in T.items():
    mu0=pts[0][3]*pts[0][4]
    s0=np.array([mu0,1.35,1000,300,300.])
    def m(p):
        out=[]
        for vp,vg,*_ in pts:
            out.append((tri(p,vp,vg)*1e3,d(lambda g:tri(p,vp,g),vg,1e-3)*1e3,1e-3/d(lambda v:tri(p,v,vg),vp,1e-2)))
        return out
    def res(q):
        p=s0*np.exp(q); r=[]
        for a,b in zip(m(p),pts): r+=[3*np.log(a[0]/b[2]),2*np.log(a[1]/b[3]),np.log(a[2]/b[4])]
        return r+list(.03*q*np.array([25,15,.2,.5,.6]))
    p=s0*np.exp(least_squares(res,np.zeros(5)).x)
    print('T {"%s", %.4g, %.4g, %.5g, %.4g, %.4g}'%(n,*p))
    for a,b in zip(m(p),pts): print('    ',b,'-> %.3g mA %.3g mA/V %.3gk'%a)
for n,pts in P.items():
    s0=np.array([9,1.35,900,6000,45,20,1e-3])
    def m(p):
        return [(pen(p,vp,vs,vg)[0]*1e3,pen(p,vp,vs,vg)[1]*1e3,d(lambda g:pen(p,vp,vs,g)[0],vg,1e-3)*1e3,1e-3/d(lambda v:pen(p,v,vs,vg)[0],vp,1e-2)) for vp,vs,vg,*_ in pts]
    def res(q):
        p=s0*np.exp(q); r=[]
        for a,b in zip(m(p),pts): r+=[3*np.log(a[0]/b[3]),np.log(a[1]/b[4]),2*np.log(a[2]/b[5]),.4*np.log(a[3]/b[6])]
        return r+list(.03*q*np.array([1.5,8,.2,.2,1,1,.3]))
    p=s0*np.exp(least_squares(res,np.zeros(7)).x)
    print('P {"%s", %.4g, %.4g, %.5g, %.5g, %.4g, %.4g, %.3g}'%(n,*p))
    for a,b in zip(m(p),pts): print('    ',b,'-> %.3g mA  %.3g mA  %.3g mA/V  %.3gk'%a)
