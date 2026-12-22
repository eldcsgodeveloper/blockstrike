#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static inline float h2(int x,int y){unsigned n=x*374761393u+y*668265263u;n=(n^(n>>13))*1274126177u;return ((n^(n>>16))&0xffffff)/16777215.f;}
static float vn(float x,float y){int i=floorf(x),j=floorf(y);float f=x-i,g=y-j;f=f*f*f*(f*(f*6-15)+10);g=g*g*g*(g*(g*6-15)+10);float a=h2(i,j),b=h2(i+1,j),c=h2(i,j+1),d=h2(i+1,j+1);return a+(b-a)*f+(c-a)*g+(a-b-c+d)*f*g;}
static float fbm(float x,float y,int o){float s=0,a=.5;for(int k=0;k<o;k++){s+=a*vn(x,y);float X=x*1.6f-y*1.2f+13.7f;y=x*1.2f+y*1.6f+5.1f;x=X;a*=.5f;}return s;}
static float ridge(float x,float y,int o){float s=0,a=.55,w=1;for(int k=0;k<o;k++){float n=1-fabsf(2*vn(x,y)-1);n*=n;n*=w;w=n*1.6f;if(w>1)w=1;s+=a*n;float X=x*1.6f-y*1.2f+3.7f;y=x*1.2f+y*1.6f+9.1f;x=X;a*=.48f;}return s;}
static int alp;
static float H(float x,float y,int o){float r=sqrtf(x*x+y*y);
 if(alp){float w=r<250?0:r>2600?1:(r-250)/2350;w=w*w*(3-2*w);float dx=fbm(x/900,y/900,3)*260;return -8+w*(ridge((x+dx)/1500+7,(y-dx)/1500+3,o)*760+fbm(x/2600,y/2600,3)*340-130)+fbm(x/160,y/160,o>5?4:3)*30*(r>250);}
 float w=r<200?0:r>2200?1:(r-200)/2000;w=w*w*(3-2*w);return -8+w*(fbm(x/900+4,y/900+9,o)*520-120+ridge(x/1700,y/1700,4)*180)+fbm(x/120,y/120,3)*10*(r>200);}
int main(int c,char**v){alp=atoi(v[1]);float sx=atof(v[2]),sy=atof(v[3]),sz=atof(v[4]);float L=sqrtf(sx*sx+sy*sy+sz*sz);sx/=L;sy/=L;sz/=L;
 int W=8192,HH=1536;float e0=0,e1=(alp?20.f:11.f)*M_PI/180;float*im=calloc(W*HH*4,4);
 float hz[3]={alp?.70f:.72f,alp?.74f:.74f,alp?.79f:.75f};
 for(int i=0;i<W;i++){float a=(i+.5f)/W*2*M_PI,cx=cosf(a),cz=sinf(a);int top=HH;/*rows filled from bottom*/
  for(float r=205;r<(alp?9000:7000);r*=1.0016f){float x=cx*r,z=cz*r,y=H(x,z,9);float el=atan2f(y-2,r);int row=(int)((1-(el-e0)/(e1-e0))*HH);if(row>=top)continue;if(row<0)row=0;
   float e=fmaxf(1.2f,r*.0016f);float nx=H(x-e,z,10)-H(x+e,z,10),nz=H(x,z-e,10)-H(x,z+e,10),ny=2*e;float q=sqrtf(nx*nx+ny*ny+nz*nz);nx/=q;ny/=q;nz/=q;
   float d=nx*sx+ny*sy+nz*sz;if(d<0)d=0;float sh=1;for(int k=1;k<14&&sh>0;k++){float t=k*k*5.f+8;float hh=H(x+sx*t,z+sz*t,6)-(y+sy*t);if(hh>0)sh=fmaxf(0,sh-hh*.12f);}
   float n1=fbm(x/45,z/45,4),n2=fbm(x/9,z/9,3),R,G,B;
   if(alp){float sn=(ny-.44f+(n1-.47f)*.6f+(n2-.45f)*.35f)*6;sn=sn<0?0:sn>1?1:sn;float rk=.10f+n2*.16f;R=rk*1.02f+(.86f-rk)*sn;G=rk*1.0f+(.89f-rk)*sn;B=rk*1.03f+(.95f-rk)*sn;
     float tl=(120+n1*160-y)/90;float f=tl<0?0:tl>1?1:tl;f*=ny>.55f?1:.35f;float t=.030f+.05f*n2+(n2>.45f?.30f*(n2-.45f)*6:0);R+=(t*.85f-R)*f;G+=(t-G)*f;B+=(t*.95f-B)*f;}
   else{float n3=fbm(x/5,z/5,2),g=n2*.08f+.055f+n3*.04f;float fo=(n1*.55f+n3*.45f-.36f)*5;fo=fo<0?0:fo>1?1:fo;float dr=.24f+n2*.12f;R=dr*1.05f+(g*.75f-dr*1.05f)*fo;G=dr*.92f+(g-dr*.92f)*fo;B=dr*.60f+(g*.45f-dr*.6f)*fo;float rk=(.72f-ny)*6;rk=rk<0?0:rk>1?1:rk;R+=(.33f-R)*rk*.7f;G+=(.30f-G)*rk*.7f;B+=(.26f-B)*rk*.7f;}
   float dl=d*sh*1.75f,am=.26f+.24f*ny;R*=dl*1.04f+am*.86f;G*=dl+am*.97f;B*=dl*.93f+am*1.2f;
   float hzf=1-expf(-r/(alp?5200.f:2100.f)*(1.15f-.0006f*fminf(y,900)));float bl=hzf*.95f;R+=(hz[0]-R)*bl;G+=(hz[1]-G)*bl;B+=(hz[2]-B)*bl;
   for(int j=row;j<top;j++){float*p=im+(j*W+i)*4;p[0]=B;p[1]=G;p[2]=R;p[3]=1;}top=row;}}
 fwrite(im,4,(size_t)W*HH*4,stdout);return 0;}
