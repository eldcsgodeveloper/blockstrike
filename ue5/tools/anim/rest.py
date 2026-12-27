from poseview import *
import pickle
kit.gun=gs; GR=pickle.load(open('grips.pkl','rb'))
def V(a): a=np.asarray(a,'f8'); return a/np.linalg.norm(a)
LH=BI['LeftHand']; IW,IQ,_=world(I.sc,I.pos[0],I.rot[0])
if __name__=='__main__':
    print('old wrists',IW[HB].round(1),IW[LH].round(1)); T=[]
    from PIL import ImageDraw
    P_=[((11,-30,-13),(-.6,-.75,-.1),(-.25,-.35,.9)),((12,-31,-14),(-.8,-.55,-.1),(-.35,-.4,.85)),((12,-29,-13),(-.75,-.65,.1),(-.5,-.3,.8)),((12,-32,-14),(-.9,-.4,.0),(-.2,-.7,.7)),((13,-31,-12),(-.55,-.8,.15),(-.55,-.45,.7)),((12,-30,-14),(-.95,-.1,.1),(-.1,-.5,.85))]
    for W,f,t in P_:
        r,PP=GR['m9']; c=hold('m9',r,PP,W,basis(f,t)); im=Image.fromarray(draw('m9',c,0,W=800,H=450)); ImageDraw.Draw(im).text((5,5),f'{W}{f}{t}'); T.append(np.asarray(im))
    Image.fromarray(np.vstack([np.hstack(T[:3]),np.hstack(T[3:])])).save('/tmp/o.jpg')
