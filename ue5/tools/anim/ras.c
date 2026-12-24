#include <math.h>
#include <string.h>
// tri rasteriser: v = screen x,y,1/z per vertex (n*3), c = rgb float per vertex, f = indices; img rgb u8, zb float
void ras(const float*v,const float*c,const int*f,int nf,int W,int H,unsigned char*img,float*zb){
 for(int i=0;i<nf;i++){const float*a=v+3*f[3*i],*b=v+3*f[3*i+1],*d=v+3*f[3*i+2];const float*ca=c+3*f[3*i],*cb=c+3*f[3*i+1],*cd=c+3*f[3*i+2];
  if(a[2]<=0||b[2]<=0||d[2]<=0)continue; float mnx=fminf(a[0],fminf(b[0],d[0])),mxx=fmaxf(a[0],fmaxf(b[0],d[0])),mny=fminf(a[1],fminf(b[1],d[1])),mxy=fmaxf(a[1],fmaxf(b[1],d[1]));
  int x0=mnx<0?0:(int)mnx,x1=mxx>W-1?W-1:(int)mxx,y0=mny<0?0:(int)mny,y1=mxy>H-1?H-1:(int)mxy; if(x1<x0||y1<y0||mnx>W||mny>H||mxx<0||mxy<0)continue;
  float ar=(b[0]-a[0])*(d[1]-a[1])-(b[1]-a[1])*(d[0]-a[0]); if(fabsf(ar)<1e-9)continue; float ia=1/ar;
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f,py=y+.5f; float w1=((px-a[0])*(d[1]-a[1])-(py-a[1])*(d[0]-a[0]))*ia,w2=((b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0]))*ia,w0=1-w1-w2; if(w0<0||w1<0||w2<0)continue;
   float z=w0*a[2]+w1*b[2]+w2*d[2]; int k=y*W+x; if(z<=zb[k])continue; zb[k]=z; for(int q=0;q<3;q++){float t=w0*ca[q]+w1*cb[q]+w2*cd[q]; img[3*k+q]=t<0?0:t>255?255:(unsigned char)t;}}}}
