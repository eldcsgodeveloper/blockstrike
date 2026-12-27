"""Works out how each knife is held and keeps it."""
from grip import *
import sys
def G_(k,fw=7.4,deep=3.1,tilt=16,along=0.,th=(2.6,2.6,.6),edge=None):
    a=np.radians(tilt); A=-ACR*np.cos(a)+FWD*np.sin(a); c=FWD*fw+PAL*deep-ACR*.3+A*along; return dict(cen=c,axis=A,edge=FWD if edge is None else edge,thumb=c-A*along+A*th[0]+PAL*th[1]+FWD*th[2])
SET=dict(m9=G_('m9',along=1.0),bowie=G_('bowie',along=.6,deep=2.9),butterfly=G_('butterfly',deep=2.35,fw=7.6,along=-.4,th=(3.2,1.7,.4)),flip=G_('flip',deep=2.35,fw=7.6,along=.4,th=(3.2,1.6,.2)),stiletto=G_('stiletto',deep=2.2,fw=7.6,along=.2,th=(3.2,1.6,.3)))
if __name__=='__main__':
    f='grips.pkl'; R_=pickle.load(open(f,'rb')) if os.path.exists(f) else {}
    for k in sys.argv[1:] or SET: R_[k]=close(k,**SET[k]); print('----')
    pickle.dump(R_,open(f,'wb'))
