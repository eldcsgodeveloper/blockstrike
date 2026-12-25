#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
// heights in metres per 2 m cell; prints earliest mutual sight for two spawn sets, and per route
int W,H; float *h; 
static int los(int a,int b){ float x0=a%W+.5f,y0=a/W+.5f,x1=b%W+.5f,y1=b/W+.5f; float d=hypotf(x1-x0,y1-y0); int n=(int)(d*6)+1; float za=(h[a]<1.6f?h[a]:0)+1.7f, zb=(h[b]<1.6f?h[b]:0)+1.5f; for(int i=1;i<n;i++){ float t=(float)i/n; int cx=(int)(x0+(x1-x0)*t),cy=(int)(y0+(y1-y0)*t); int c=cy*W+cx; if(c==a||c==b)continue; if(h[c]>za+(zb-za)*t) return 0;} return 1; }
static void bfs(int*src,int ns,float*T){ int N=W*H; char*done=calloc(N,1); for(int i=0;i<N;i++)T[i]=1e9; for(int i=0;i<ns;i++)T[src[i]]=0; for(;;){ int b=-1; float m=1e8; for(int i=0;i<N;i++) if(!done[i]&&T[i]<m){m=T[i];b=i;} if(b<0)break; done[b]=1; int x=b%W,y=b/W; for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){ if(!dx&&!dy)continue; int X=x+dx,Y=y+dy; if(X<0||Y<0||X>=W||Y>=H)continue; int c=Y*W+X; if(h[c]>.45f+ (h[b]<.45f?0:h[b]))continue; if(dx&&dy&&(h[y*W+X]>.45f||h[Y*W+x]>.45f))continue; float d=2.f*hypotf(dx,dy)/6.f; if(m+d<T[c])T[c]=m+d; } } free(done); }
int main(){ int nt,nc; scanf("%d %d",&W,&H); int N=W*H; h=malloc(4*N); for(int i=0;i<N;i++)scanf("%f",h+i); scanf("%d",&nt); int*t=malloc(4*nt); for(int i=0;i<nt;i++)scanf("%d",t+i); scanf("%d",&nc); int*c=malloc(4*nc); for(int i=0;i<nc;i++)scanf("%d",c+i); float*A=malloc(4*N),*B=malloc(4*N); bfs(t,nt,A); bfs(c,nc,B);
 float best=1e9;int ba=0,bb=0; for(int a=0;a<N;a++)if(A[a]<60)for(int b=0;b<N;b++)if(B[b]<60){float m=A[a]>B[b]?A[a]:B[b]; if(m<best&&los(a,b)){best=m;ba=a;bb=b;}}
 int open=0; for(int i=0;i<N;i++)if(A[i]<1e8)open++;
 printf("rush %.1f %d %d open %d\n",best,ba,bb,open);
 int q; while(scanf("%d",&q)==1){ // a route as cells, then hold cells: when does a man walking it first see a post that is manned
  int*r=malloc(4*q); for(int i=0;i<q;i++)scanf("%d",r+i); int nh; scanf("%d",&nh); int*hh=malloc(4*nh); for(int i=0;i<nh;i++)scanf("%d",hh+i);
  float tt=0; int cur=-1; float first=-1; float*D=malloc(4*N); float base=0; int *path=malloc(4*N);
  for(int k=0;k<q;k++){ int tgt=r[k]; int s1=cur; if(cur<0){bfs(t,nt,D);}else bfs(&s1,1,D); if(D[tgt]>1e8){printf("x ");continue;} int L=0,p=tgt; while(D[p]>0&&L<N){path[L++]=p; int x=p%W,y=p/W,bn=-1; float bm=D[p]; for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int X=x+dx,Y=y+dy; if(X<0||Y<0||X>=W||Y>=H)continue; int cc=Y*W+X; float w=2.f*hypotf(dx,dy)/6.f; if(D[cc]<bm&&fabsf(D[cc]+w-D[p])<1e-3f){bm=D[cc];bn=cc;}} if(bn<0)break; p=bn;} for(int i=L-1;i>=0;i--){ float at=base+D[path[i]]; if(first<0) for(int j=0;j<nh;j++) if(B[hh[j]]<=at&&los(path[i],hh[j])){first=at;break;} } base+=D[tgt]; cur=tgt; }
  float ct=1e9; for(int j=0;j<nh;j++) if(B[hh[j]]<ct)ct=B[hh[j]]; printf("route contact %.1f end %.1f ctfirst %.1f\n",first,base,ct); free(D);free(path);free(r);free(hh);} }
