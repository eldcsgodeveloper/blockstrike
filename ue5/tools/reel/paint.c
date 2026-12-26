// A painter's hand: each pixel takes the calmest of eight wedges around it (Kuwahara with soft weights), leaning along the strokes of the picture.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
typedef unsigned char u8;
void paint(const u8*in,u8*out,const float*ang,const float*aniso,int W,int H,int R,float q){
 int N=(2*R+1)*(2*R+1);
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float a=ang[y*W+x],A=aniso[y*W+x],c=cosf(a),s=sinf(a),ea=1.f/(1.f+A),eb=1.f+A; if(eb>2.2f)eb=2.2f; if(ea<.45f)ea=.45f;
  float m[8][3]={{0}},v[8]={0},w[8]={0};
  for(int j=-R;j<=R;j++){int Y=y+j;if(Y<0)Y=-Y;if(Y>=H)Y=2*H-2-Y;for(int i=-R;i<=R;i++){
   float u=(c*i+s*j)*ea/R,t=(-s*i+c*j)*eb/R,d=u*u+t*t;if(d>1.f)continue;
   int X=x+i;if(X<0)X=-X;if(X>=W)X=2*W-2-X;const u8*p=in+3*(Y*W+X);float g=expf(-2.2f*d),L=.11f*p[0]+.59f*p[1]+.3f*p[2];
   int k=d<1e-6f?-1:(int)((atan2f(t,u)+3.14159265f)*8.f/6.2831853f)&7;
   for(int z=(k<0?0:k);z<=(k<0?7:k);z++){m[z][0]+=g*p[0];m[z][1]+=g*p[1];m[z][2]+=g*p[2];v[z]+=g*L*L;w[z]+=g;}
  }}
  float o0=0,o1=0,o2=0,S=0;
  for(int z=0;z<8;z++){if(w[z]<=0)continue;float b=m[z][0]/w[z],g=m[z][1]/w[z],r=m[z][2]/w[z],L=.11f*b+.59f*g+.3f*r,V=v[z]/w[z]-L*L;if(V<0)V=0;float k=1.f/(1.f+powf(V*.05f,q*.5f));o0+=k*b;o1+=k*g;o2+=k*r;S+=k;}
  u8*o=out+3*(y*W+x);o[0]=(u8)(o0/S+.5f);o[1]=(u8)(o1/S+.5f);o[2]=(u8)(o2/S+.5f);
 }
}
