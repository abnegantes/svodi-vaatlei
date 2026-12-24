#include <cmath>
#include <cstdio>
#include <algorithm>
#include <random>
using namespace std;
constexpr int W=1672,H=940,N=600;
constexpr float tau=6.28318530718f;
using U=unsigned char;
U base[H][W][3],out[H][W][3];
struct V{float r,g,b; V operator*(float f)const{return {r*f,g*f,b*f};} V operator+(V a)const{return {r+a.r,g+a.g,b+a.b};}};
V img[H][W];
float sat(float v){return clamp(v,0.f,1.f);}
float smooth(float v){v=sat(v);return v*v*(3-2*v);}
float mixf(float a,float b,float t){return a+(b-a)*t;}
mt19937 rnd(9765);
float R(){return float(rnd())/float(rnd.max());}
float grid[256][256];
float noise(float x,float y){
 int i=floorf(x),j=floorf(y);float a=smooth(x-i),b=smooth(y-j);
 auto g=[](int x,int y){return grid[y&255][x&255];};
 return mixf(mixf(g(i,j),g(i+1,j),a),mixf(g(i,j+1),g(i+1,j+1),a),b);
}
float fog(float x,float y,float t){
 float z=0,m=1;
 for(int k=0;k<5;k++){
 z+=m*noise(x+0.35*cosf(t+k),y+.21*sinf(t+k));m*=.54;
 float q=x;x=1.82*x+1.01*y+5;y=1.82*y-1.01*q+22;
 }return z;
}
void glow(float x,float y,float s,V c,float aspect=1){
 int w=ceil(3*s),h=ceil(3*s*aspect);
 for(int j=max(0,int(y)-h);j<=min(H-1,int(y)+h);j++)
 for(int i=max(0,int(x)-w);i<=min(W-1,int(x)+w);i++){
 float a=(i-x)/s,b=(j-y)/(s*aspect);img[j][i]=img[j][i]+c*expf(-.5f*(a*a+b*b));}
}
struct Lamp{float x,y,r;};
Lamp lights[]={{690,335,1.3},{802,466,.7},{1430,157,.8},{1438,271,.85},{1295,478,1},{1261,574,.72},{1362,665,.83}};
#include "fabric.h"
float mist[H/4+2][W/4+2];
void frame(int k){
 float t=tau*(k%N)/N,phase=t/tau;
 for(int j=0;j<=H/4;j++)for(int i=0;i<=W/4;i++){
 float x=i*4,y=j*4;
 float f=0;
 if(x>420){
 for(int a=0;a<3;a++){
 float X=(x-390*phase)/(124-24*a)+31*a,Y=(y+17*sinf(t))/(79-16*a);
 float w=smooth(phase);
 float v=mixf(fog(X,Y,t),fog(X+390.f/(124-24*a),Y,t),w);
 f+=v*(.5-.09*a);}
 }
 mist[j][i]=f;
 }
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 V v=clean[y][x];
 if(x>430){
 int i=x/4,j=y/4;float a=x%4*.25,b=y%4*.25;
 float m=mixf(mixf(mist[j][i],mist[j][i+1],a),mixf(mist[j+1][i],mist[j+1][i+1],a),b);
 if(y>740&&x>1400){auto p=base[y][x];float a=smooth((y-740)/52.f)*smooth((x-1400)/30.f); v=v*(1-a)+V{float(p[0]),float(p[1]),float(p[2])}*a;}
 float sky=smooth((x-1080)/76.f)*smooth((775-y)/85.f)*smooth((v.b-v.r-14)/49.f);
 float low=smooth((x-456)/570.f)*smooth((y-587)/160.f)*smooth((874-y)/110.f);
 float floorFog=smooth((m+.4)*.85)*low;
 v=v+V{16,33,45}*(sky*(m+.14*sinf(t+y*.005)))+V{17,31,43}*floorFog;
 }
 img[y][x]=v;
 }
 for(int id:{0,1,2,3})drawFabric(id,t);
 int n=0;for(auto l:lights){
 if(n==2||n==3){auto a=wind(3,l.x,l.y,t);l.x+=a.x;l.y+=a.y;}
 float z=t*2+n*1.14f;
 float f=l.r*(.42+.18*cosf(z)+.22*sinf(3*t-.8*n)+.06*sinf(7*t+n));n++;
 V c=V{1,.44,.14}*f;
 glow(l.x,l.y,28*l.r,c*13);glow(l.x,l.y,7*l.r,c*54);glow(l.x,l.y,1.7*l.r,c*111);
 if(n==1||n==5){float r=n==1?41:20;
 glow(l.x+r*cosf(z),l.y+r*sinf(z),1.25,c*105);glow(l.x+r*cosf(z),l.y+r*sinf(z),5,c*18);}
 }
 glow(1120,818,104,V{10,5,2}*(.65+.35*sinf(2*t)),.1);
 mt19937 gen(731);auto r=[&](){return float(gen())/float(gen.max());};
 for(int a=0;a<370;a++){
 float x=365+r()*1400,y=70+r()*820,d=r(),s=r(),p=r(),q=r(),u=fmodf(phase*(1+(a%3))+p,1.f);
 float h=sin(u*tau*.5);h*=h;
 x+=u*(25+74*d)+10*sinf(t*2+q*tau);y-=u*(60+140*d)+8*cosf(t*3+p*tau);
 if(x<460||x>W||y<0||(x>976&&x<1060&&y>335&&y<540))continue;
 float rad=.47+d*d*.93; if(a%19==0){rad=3.3;h*=.22;}
 V c=(s>.69||x<900?V{153,86,34}:V{62,111,156})*(h*(.32+.54*q)*(.8+.2*cosf(5*t+p*tau)));
 glow(x,y,rad,c);glow(x,y,rad*2.7,c*.11);
 }
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 float u=(2*x+1.f)/W-1, w=(2*y+1.f)/H-1; float t=(u*u+w*w)*.5f; auto v=img[y][x]*(1-.17f*t*t);v=v*(.78f+.22f*smooth(x/840.f));auto p=out[y][x];p[0]=clamp(v.r+.5f,0.f,255.f);p[1]=clamp(v.g+.5f,0.f,255.f);p[2]=clamp(v.b+.5f,0.f,255.f);}
 fwrite(out,1,sizeof out,stdout);
}
#include "actor.inc"
int main(int argc,char**argv){
 if(fread(base,1,sizeof base,stdin)!=sizeof base)return 1;
 if(fread(original,1,sizeof original,stdin)!=sizeof original)return 2;
 stageActor();
 makeLayers();
 for(auto &row:grid)for(float &v:row)v=2*R()-1;
 if(argc>1){for(int i=1;i<argc;i++)frame(atoi(argv[i]));}else for(int i=0;i<N;i++)frame(i);
}
