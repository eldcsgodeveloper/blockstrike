import sys,numpy as np,cv2; sys.path.insert(0,'/home/claude/ue/fin')
from glb import *
from mathutils.bvhtree import BVHTree
import mathutils
H='/home/claude/ue/ImportH/Meshes/'
def load():
    P={}
    for f in ('Guns_0','Guns_1','Guns_m4','Near_0','Near_1','Near_m4'):
        for n,pr in read(H+f+'.glb')[0]: P[n]=[(m,A['POSITION'][0].astype('f8'),I.reshape(-1,3)) for m,A,I in pr]
    return P
def tri(pr):
    V=[];T=[];b=0
    for m,v,i in pr: V.append(v);T.append(i+b);b+=len(v)
    return np.concatenate(V),np.concatenate(T)
def frame(V):
    """barrel, up and side of a gun in its own space, in metres"""
    c=V.mean(0); w,E=np.linalg.eigh(np.cov((V-c).T)); f=E[:,2]; s=E[:,0]; u=np.cross(s,f)
    a=(V-c)@f; lo,hi=a.min(),a.max(); L=hi-lo
    # the muzzle end is thin
    th=lambda k:np.ptp(((V-c)@u)[k]); 
    if th(a<lo+.12*L)<th(a>hi-.12*L): f=-f
    q=(V-c)@u
    return c,f,u,s
