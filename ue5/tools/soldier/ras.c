// gcc -O3 -march=native -ffast-math -shared -fPIC -o ras.so ras.c -lm
#include <math.h>
#include <string.h>
static inline float h3(int x,int y,int z,int s){ unsigned n=(unsigned)x*374761393u+(unsigned)y*668265263u+(unsigned)z*2147483647u*1u+(unsigned)z*1274126177u+(unsigned)s*974711u; n=(n^(n>>13))*1274126177u; n^=n>>16; return (n&0xffffff)/16777215.f; }
static inline float n3(float x,float y,float z,int s){ float fx=floorf(x),fy=floorf(y),fz=floorf(z); int i=fx,j=fy,k=fz; x-=fx;y-=fy;z-=fz; x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 float a=h3(i,j,k,s),b=h3(i+1,j,k,s),c=h3(i,j+1,k,s),d=h3(i+1,j+1,k,s),e=h3(i,j,k+1,s),f=h3(i+1,j,k+1,s),g=h3(i,j+1,k+1,s),h=h3(i+1,j+1,k+1,s);
 a+=(b-a)*x;c+=(d-c)*x;e+=(f-e)*x;g+=(h-g)*x;a+=(c-a)*y;e+=(g-e)*y;return a+(e-a)*z; }
// smooth noise in space, 0..1; P: n x 3 in cm, sc: size of the coarsest step per axis
void fbm(const float*P,const unsigned char*M,long n,float sx,float sy,float sz,int oct,float rough,int seed,float*o){
 for(long i=0;i<n;i++){ if(!M[i]){o[i]=.5f;continue;} float x=P[i*3]/sx+seed*7.31f,y=P[i*3+1]/sy+seed*3.17f,z=P[i*3+2]/sz+seed*5.77f,a=1,t=0,s=0; for(int k=0;k<oct;k++){ s+=a*n3(x,y,z,seed+k*17); t+=a; a*=rough; x=x*2.03f+1.7f; y=y*2.03f+9.2f; z=z*2.03f+4.1f; } o[i]=s/t; } }
// triangles over the picture: A holds na values per corner (already unrolled per triangle), id one number per triangle
void raster(int W,int H,long nt,const float*uv,const float*A,int na,const int*id,float*O,int*I){
 for(long t=0;t<nt;t++){ const float*p=uv+t*6; float ax=p[0]*W-.5f,ay=p[1]*H-.5f,bx=p[2]*W-.5f,by=p[3]*H-.5f,cx=p[4]*W-.5f,cy=p[5]*H-.5f; float d=(bx-ax)*(cy-ay)-(cx-ax)*(by-ay); if(fabsf(d)<1e-9f) continue;
  int x0=floorf(fminf(ax,fminf(bx,cx)))-1,x1=ceilf(fmaxf(ax,fmaxf(bx,cx)))+1,y0=floorf(fminf(ay,fminf(by,cy)))-1,y1=ceilf(fmaxf(ay,fmaxf(by,cy)))+1; if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=W)x1=W-1;if(y1>=H)y1=H-1;
  for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++){ float w1=((x-ax)*(cy-ay)-(cx-ax)*(y-ay))/d,w2=((bx-ax)*(y-ay)-(x-ax)*(by-ay))/d,w0=1-w1-w2; if(w0<-1e-4f||w1<-1e-4f||w2<-1e-4f) continue; long k=(long)y*W+x; I[k]=id[t]; const float*a=A+t*3*na; for(int c=0;c<na;c++) O[k*na+c]=w0*a[c]+w1*a[na+c]+w2*a[2*na+c]; } } }
