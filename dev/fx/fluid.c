// small 3D gas simulation and volume renderer for the effect flipbooks: ./fluid kind seed frames px out.raw
// kinds: 0 fireball, 1 dust puff, 2 lingering smoke. Writes frames of px*px*4 bytes: light, heat, 0, density
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define N 112
#define NN (N*N*N)
#define I(x,y,z) ((x)+N*((y)+N*(z)))
typedef float *F; static F u,v,w,u0,v0,w0,d,d0,t,t0,p,q,dv,L; static unsigned sd;
static float rnd(){sd=sd*1664525u+1013904223u;return (sd>>8)/16777216.f;}
static float cl(float a,float l,float h){return a<l?l:a>h?h:a;}
static float smp(F f,float x,float y,float z){x=cl(x,0,N-1.001f);y=cl(y,0,N-1.001f);z=cl(z,0,N-1.001f);int i=x,j=y,k=z;float a=x-i,b=y-j,c=z-k;
 #define G(a_,b_,c_) f[I(i+a_,j+b_,k+c_)]
 return ((G(0,0,0)*(1-a)+G(1,0,0)*a)*(1-b)+(G(0,1,0)*(1-a)+G(1,1,0)*a)*b)*(1-c)+((G(0,0,1)*(1-a)+G(1,0,1)*a)*(1-b)+(G(0,1,1)*(1-a)+G(1,1,1)*a)*b)*c;}
static float hsh(int x,int y,int z){unsigned h=x*374761393u+y*668265263u+z*1440662683u+sd*69069u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffff)/65535.f;}
static float vn(float x,float y,float z){int i=floorf(x),j=floorf(y),k=floorf(z);float a=x-i,b=y-j,c=z-k;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
 #define H(p_,q_,r_) hsh(i+p_,j+q_,k+r_)
 return ((H(0,0,0)*(1-a)+H(1,0,0)*a)*(1-b)+(H(0,1,0)*(1-a)+H(1,1,0)*a)*b)*(1-c)+((H(0,0,1)*(1-a)+H(1,0,1)*a)*(1-b)+(H(0,1,1)*(1-a)+H(1,1,1)*a)*b)*c;}
static float fbm(float x,float y,float z){float s=0,a=.5f;for(int o=0;o<5;o++){s+=a*vn(x,y,z);x*=2.03f;y*=2.03f;z*=2.03f;a*=.5f;}return s;}
static void adv(F o,F f,float dt){ // MacCormack, clamped: keeps the small curls
 #pragma omp parallel for
 for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){int i=I(x,y,z);q[i]=smp(f,x-dt*u0[i],y-dt*v0[i],z-dt*w0[i]);}
 #pragma omp parallel for
 for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){int i=I(x,y,z);float X=x-dt*u0[i],Y=y-dt*v0[i],Z=z-dt*w0[i];float b=smp(q,x+dt*u0[i],y+dt*v0[i],z+dt*w0[i]);float r=q[i]+.5f*(f[i]-b);
  int a=cl(X,0,N-2),c=cl(Y,0,N-2),e=cl(Z,0,N-2);float lo=1e9,hi=-1e9;for(int n=0;n<8;n++){float g=f[I(a+(n&1),c+((n>>1)&1),e+(n>>2))];if(g<lo)lo=g;if(g>hi)hi=g;}o[i]=r<lo||r>hi?q[i]:r;}
}
static void project(F ex){
 #pragma omp parallel for
 for(int z=1;z<N-1;z++)for(int y=1;y<N-1;y++)for(int x=1;x<N-1;x++){int i=I(x,y,z);dv[i]=-.5f*(u[i+1]-u[i-1]+v[i+N]-v[i-N]+w[i+N*N]-w[i-N*N])+(ex?ex[i]:0);}
 for(int it=0;it<46;it++)for(int c=0;c<2;c++){
 #pragma omp parallel for
 for(int z=1;z<N-1;z++)for(int y=1;y<N-1;y++)for(int x=1+((y+z+c)&1);x<N-1;x+=2){int i=I(x,y,z);float r=(dv[i]+p[i+1]+p[i-1]+p[i+N]+p[i-N]+p[i+N*N]+p[i-N*N])/6;p[i]+=1.7f*(r-p[i]);}}
 #pragma omp parallel for
 for(int z=1;z<N-1;z++)for(int y=1;y<N-1;y++)for(int x=1;x<N-1;x++){int i=I(x,y,z);u[i]-=.5f*(p[i+1]-p[i-1]);v[i]-=.5f*(p[i+N]-p[i-N]);w[i]-=.5f*(p[i+N*N]-p[i-N*N]);}
}
static void conf(float e,float dt){ // vorticity confinement
 F a=u0,b=v0,c=w0,m=q;
 #pragma omp parallel for
 for(int z=1;z<N-1;z++)for(int y=1;y<N-1;y++)for(int x=1;x<N-1;x++){int i=I(x,y,z);a[i]=.5f*(w[i+N]-w[i-N]-v[i+N*N]+v[i-N*N]);b[i]=.5f*(u[i+N*N]-u[i-N*N]-w[i+1]+w[i-1]);c[i]=.5f*(v[i+1]-v[i-1]-u[i+N]+u[i-N]);m[i]=sqrtf(a[i]*a[i]+b[i]*b[i]+c[i]*c[i]);}
 #pragma omp parallel for
 for(int z=2;z<N-2;z++)for(int y=2;y<N-2;y++)for(int x=2;x<N-2;x++){int i=I(x,y,z);float X=m[i+1]-m[i-1],Y=m[i+N]-m[i-N],Z=m[i+N*N]-m[i-N*N],l=e*dt/(sqrtf(X*X+Y*Y+Z*Z)+1e-5f);u[i]+=l*(Y*c[i]-Z*b[i]);v[i]+=l*(Z*a[i]-X*c[i]);w[i]+=l*(X*b[i]-Y*a[i]);}
}
int main(int ac,char**av){int kind=atoi(av[1]),FR=atoi(av[3]),P=atoi(av[4]);sd=atoi(av[2])*7919+13;FILE*o=fopen(av[5],"wb");F*all[]={&u,&v,&w,&u0,&v0,&w0,&d,&d0,&t,&t0,&p,&q,&dv,&L};for(int i=0;i<14;i++)*all[i]=calloc(NN,4);F ex=calloc(NN,4);
 float C=(N-1)/2.f,cy=kind==0?N*.36f:kind==1?C:N*.42f;int sub=2;F D2=calloc(NN,4);float zoom=kind==0?.98f:kind==1?.60f:.62f;
 for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){int i=I(x,y,z);float X=x-C,Y=y-cy,Z=z-C,r=sqrtf(X*X+Y*Y+Z*Z)+1e-4f;float n=fbm(x*.07f,y*.07f,z*.07f),n2=fbm(x*.15f+9,y*.15f,z*.15f),R=(kind==0?11:kind==1?9:15)*(.45f+1.25f*n);
  if(r<R){float k=1-r/R;k=k>.35f?1:k/.35f;d[i]=k*(.6f+.8f*n2);t[i]=kind==0?k*(1.0f+.5f*n2):0;}
  float sp=(kind==0?2.4f:kind==1?3.4f:.9f)*expf(-r*r/(kind==0?320:260));float a=fbm(X/r*2.2f+20,Y/r*2.2f+20,Z/r*2.2f+20);a=powf(a*1.9f,3);u[i]=X/r*sp*a+(vn(x*.09f,y*.09f,z*.09f+50)-.5f)*sp;v[i]=Y/r*sp*a+(vn(x*.09f+70,y*.09f,z*.09f)-.5f)*sp;w[i]=Z/r*sp*a+(vn(x*.09f,y*.09f+90,z*.09f)-.5f)*sp;}
 unsigned char*im=malloc(P*P*4);
 for(int f=0;f<FR;f++){
  for(int s=0;s<sub;s++){float dt=kind==0?1.0f:1.0f,age=(f*sub+s)/(float)(FR*sub);
   #pragma omp parallel for
   for(int i=0;i<NN;i++){ex[i]=kind==0&&age<.12f?t[i]*.30f*(1-age/.12f):0; v[i]+=dt*(kind==0?t[i]*.075f-d[i]*.004f:kind==2?.012f*d[i]:0);}
   conf(kind==0?.95f:.60f,dt);project(ex);
   memcpy(u0,u,NN*4);memcpy(v0,v,NN*4);memcpy(w0,w,NN*4);memcpy(d0,d,NN*4);memcpy(t0,t,NN*4);
   {F U=malloc(NN*4),V=malloc(NN*4),W=malloc(NN*4);memcpy(U,u0,NN*4);memcpy(V,v0,NN*4);memcpy(W,w0,NN*4);adv(u,U,dt);adv(v,V,dt);adv(w,W,dt);free(U);free(V);free(W);}adv(d,d0,dt);adv(t,t0,dt);
   float drag=kind==1?.965f:kind==2?.985f:.985f;
   #pragma omp parallel for
   for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){int i=I(x,y,z);float T=t[i];if(kind==0){float c=.006f+.011f*T*T;float nT=T-c*T-.0024f;nT=nT<0?0:nT;d[i]+=(T-nT)*.55f;t[i]=nT;d[i]*=.993f;}else d[i]*=.997f;u[i]*=drag;v[i]*=drag;w[i]*=drag;
    int e=x;if(N-1-x<e)e=N-1-x;if(y<e)e=y;if(N-1-y<e)e=N-1-y;if(z<e)e=z;if(N-1-z<e)e=N-1-z;if(e<9){float k=e/9.f;d[i]*=.86f+.14f*k;t[i]*=.8f+.2f*k;if(e<2){d[i]=0;t[i]=0;}}}
  }
  // the grid blurs with time: eat the density away with fine noise so thin smoke stays wispy instead of going soft
  {float A=(f+1.f)/FR,er=(kind==0?.10f:.16f)+.62f*A;float sh=f*.05f;
  #pragma omp parallel for schedule(dynamic)
  for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){int i=I(x,y,z);float D=d[i];if(D<.003f){D2[i]=0;continue;}float n=fbm(x*.13f+u[i]*2,y*.13f-sh,z*.13f)*1.03f;float m=cl((n-.5f*er)/(1-.5f*er)*1.7f-.25f*er,0,1.5f);D2[i]=D*((1-er)+er*m*1.5f);}}
  // light from above, left and slightly in front
  float lx=-.46f,ly=.80f,lz=-.38f,kd=kind==0?.20f:kind==1?.16f:.15f;
  #pragma omp parallel for schedule(dynamic)
  for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){int i=I(x,y,z);if(D2[i]<.004f){L[i]=1;continue;}float s=0,X=x,Y=y,Z=z;for(int k=0;k<24;k++){X+=lx*2;Y+=ly*2;Z+=lz*2;if(X<0||Y<0||Z<0||X>N-1||Y>N-1||Z>N-1)break;s+=smp(D2,X,Y,Z)*2;}L[i]=.72f*expf(-s*kd)+.28f*expf(-s*kd*.22f);}
  float dens=kind==0?.30f:kind==1?.27f:.22f;
  #pragma omp parallel for schedule(dynamic)
  for(int py=0;py<P;py++)for(int px=0;px<P;px++){float X=((px+.5f)/P-.5f)*zoom*N+C,Y=C-((py+.5f)/P-.5f)*zoom*N,T=1,li=0,he=0,wt=0;for(float Z=0;Z<N-1&&T>.01f;Z+=.75f){float D=smp(D2,X,Y,Z),H=smp(t,X,Y,Z);if(D<.002f&&H<.02f)continue;float a=1-expf(-(D*dens+H*.10f)*.75f);li+=T*a*smp(L,X,Y,Z);he+=T*a*H;wt+=T*a;T*=1-a;}
   unsigned char*c=im+4*(py*P+px);if(wt>1e-4f){li/=wt;he/=wt;}c[0]=255*cl(li,0,1);c[1]=255*cl(he*.85f,0,1);c[2]=0;c[3]=255*cl(1-T,0,1);}
  fwrite(im,1,P*P*4,o);
 }
 fclose(o);return 0;}
