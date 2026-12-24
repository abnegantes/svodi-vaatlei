// Fabric selection in source coordinates. Each strip has its own fixed support and free edge.
#include <vector>
struct P{float x,y;};
using Path=vector<P>;
struct Fabric{
 int id,x0,y0,x1,y1;
 Path shape;
};
vector<Fabric> pieces={
 {0,730,0,860,401,{{761,0},{825,0},{827,306},{788,390},{759,390}}},
 {1,927,505,1112,749,{{993,512},{1068,512},{1090,710},{1072,740},{990,740},{954,702}}},
 {2,931,443,1067,740,{{1016,453},{1045,473},{1030,595},{1004,680},{953,719},{970,612},{988,560}}},
 {3,1300,45,1672,825,{{1310,66},{1410,69},{1672,166},{1672,816},{1446,816},{1403,628},{1380,536},{1412,475},{1413,396},{1369,320},{1353,237},{1328,170}}}
};
float mask[4][H][W];
V tex[4][H][W],clean[H][W];
bool inside(const Path& p,float x,float y){
 bool b=false;
 for(int i=0,j=p.size()-1;i<p.size();j=i++){
  auto a=p[i],c=p[j];if((a.y>y)!=(c.y>y)&&x<(c.x-a.x)*(y-a.y)/(c.y-a.y)+a.x)b=!b;
 }return b;
}
float key(int id,int x,int y,V c){
 if(id==3){
  float blue=c.b-c.r;
  float mid=mixf(47,22,smooth((y-110)/250.f))*mixf(1,.58,smooth((y-680)/110.f));
  if(y>719&&x<1510+(y-710)*1.5)return 1;
  if(y>770)return 1;

  return max(smooth((mid+12-blue)/22),smooth((c.r/max(c.b,1.f)-.22f)/.235f));
 }
 if(id==0)return smooth((c.r-c.b+15)/9);
 if(id==1||id==2)return smooth((34-(c.b-c.r))/11);
 return 1;
}
void makeLayers(){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
 auto p=base[y][x];clean[y][x]={float(p[0]),float(p[1]),float(p[2])};}
 // Lift overlapping fabrics from front to back. Diffuse the hidden backing only under cloth.
 for(int i:{0,2,1,3}){
 auto& f=pieces[i];
 auto &m=mask[i];auto& l=tex[i];vector<int> holes;
 for(int y=f.y0;y<f.y1;y++)for(int x=f.x0;x<f.x1;x++){
 V v=clean[y][x];l[y][x]=v;
 if(inside(f.shape,x,y))m[y][x]=key(i,x,y,v);

 }
  {
 for(int y=f.y0;y<f.y1;y++)for(int x=f.x0;x<f.x1;x++){
 float w=m[y][x];if(w>.01){holes.push_back(y*W+x);continue;}
 if(i==2)continue;
 int d=i==0?4:2;bool near=false;for(int a=max(f.y0,y-d);a<=min(f.y1-1,y+d);a++)for(int b=max(f.x0,x-d);b<=min(f.x1-1,x+d);b++)if(m[a][b]>.12f)near=true;
 if(near)holes.push_back(y*W+x);
 }
 }
 for(int idx:holes){
 int x=idx%W,y=idx/W;
 int a=x,b=x;if(m[y][x]<=.02)continue;
 while(a>f.x0&&m[y][a]>.02)a--;
 while(b<f.x1-1&&m[y][b]>.02)b++;
 if(i==2){clean[y][x]=l[y][b]*.92f;continue;}
 if(b==W-1)clean[y][x]=l[y][a];
 else clean[y][x]=l[y][a]*((b-x)/float(b-a))+l[y][b]*((x-a)/float(b-a));
 }
 for(int pass=0;pass<140;pass++)for(int idx:holes){
 int x=idx%W,y=idx/W;
 clean[y][x]=(clean[y][x-1]+clean[y][min(x+1,W-1)]+clean[max(y-1,0)][x]+clean[y+1][x])*.25f;
 }
 for(int idx:holes){
 int x=idx%W,y=idx/W;float a=m[y][x];
 if(a>.02f){V v=(l[y][x]+clean[y][x]*(a-1))*(1/max(.42f,a));l[y][x]={max(6.f,v.r),max(6.f,v.g),max(9.f,v.b)};}
 }
 }
}
// Periodic forced response of damped cloth modes. Spatial delays transport each gust down the cloth.
struct Vertex{float x,y,z,light;};
float response(float t,float natural,int freq,float damping){
 float r=freq/natural,k=1-r*r,b=2*damping*r;
 return (k*sinf(t)-b*cosf(t))/(k*k+b*b);
}
Vertex wind(int id,float x,float y,float t){
 float dx=0,dy=0,z=0;
 float q=t*2-x*.0045f, gust=.82+.17*cosf(q)+.12*sinf(t*3-1);
 if(id==0){
 float h=sat(y/370),u=(x-795)/55;
 float a=3*t-4*h,w=6*t-10*h-2*u;
 dx=h*h*(8+gust*(20*response(a,5,3,.52)+4*sinf(w)))+h*2*sinf(w);
 z=h*(9*sinf(w)+3*sinf(9*t-15*h+5*u));
 dy=h*(-.03f*dx*dx/5+1.6f*sinf(w)+2*u*cosf(a));
 }else if(id==1||id==2){
 float h=smooth((y-(id==1?529:522))/(id==1?225.f:202.f));
 float u=(x-1025)/65, a=3*t-2.8*h-1.6*u,w=5*t-4*h-4*u;
 float free=id==1?.89f:1.46f;
 dx=h*free*(3.3+gust*(5.2*response(a,4.6,3,.62)+2.4*sinf(w)+1.2*sinf(8*t-6*h-8*u)));
 dy=h*free*(1.3*cosf(a)+1.1*sinf(w)-.14*dx);
 z=h*free*(4*sinf(w)+1.5*cosf(7*t-8*u-6*h));
 }else{
 float u=(x-1300)/372.f,b=(y-295)*.012f;
 float anchor=smooth((x-1324-70*smooth((y-280)/110))/190);
 float floor=1-smooth((y-640)/120);
 float scale=anchor*(.4+.68*sat(u))*floor*smooth((y-83)/53.f);
 if(y>326&&y<530&&x<1440)scale*=1-smooth((y-326)/65)*smooth((530-y)/65)*smooth((1440-x)/38);
 float a=3*t-8.5*u+b*.8, w=5*t-12*u+b*1.6;
 float weight=1;
 for(int i:{2,3}){
 float d=hypotf(lights[i].x-x,lights[i].y-y);weight-=.56*(1-smooth((d-16)/55));}
 float lift=18*response(a-.6f*(1-weight),5.4,3,.57)+8*weight*sinf(w)+2.7*weight*sinf(8*t-17*u+b*2.35);
 dy=scale*gust*lift;
 dx=scale*(4.4*cosf(a)-2.5*sinf(w))*smooth((W-1-x)/70);
 z=scale*9*cosf(w);
 }
 return {dx+z*(x-850)/2200,dy+z*(y-470)/2200,z,1};
}
constexpr int S=4;
Vertex mesh[H/S+3][W/S+3];
Vertex lerp(Vertex a,Vertex b,float f){
 return {mixf(a.x,b.x,f),mixf(a.y,b.y,f),mixf(a.z,b.z,f),mixf(a.light,b.light,f)};
}
Vertex field(float x,float y){
 x=clamp(x/S,0.f,float(W/S));y=clamp(y/S,0.f,float(H/S));
 int i=x,j=y;
 return lerp(lerp(mesh[j][i],mesh[j][i+1],x-i),lerp(mesh[j+1][i],mesh[j+1][i+1],x-i),y-j);
}
void drawFabric(int id,float t){
 auto &f=pieces[id];auto &m=mask[id];auto &l=tex[id];
 int x0=max(0,f.x0/S-9),x1=min(W/S+1,f.x1/S+10),y0=max(0,f.y0/S-9),y1=min(H/S+1,f.y1/S+10);
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++)mesh[j][i]=wind(id,i*S,j*S,t);
 for(int j=y0+1;j<y1;j++)for(int i=x0+1;i<x1;i++){
 float nx=(mesh[j][i-1].z-mesh[j][i+1].z)/(2*S),ny=(mesh[j-1][i].z-mesh[j+1][i].z)/(2*S);
 mesh[j][i].light=clamp((1+.31f*nx+.23f*ny)/sqrtf(1+.4f*(nx*nx+ny*ny)),.79f,1.19f);}
 for(int y=f.y0;y<f.y1;y++)for(int x=f.x0;x<f.x1;x++){
 float u=x,v=y;
 Vertex a;
 for(int k=0;k<4;k++){a=field(u,v);u=x-a.x;v=y-a.y;}
 int i=floorf(u),j=floorf(v);if(i<0||j<0||i>=W||j>=H-1)continue;
 float b=u-i,c=v-j;int r=min(i+1,W-1);
 float w0=m[j][i]*(1-b)*(1-c),w1=m[j][r]*b*(1-c),w2=m[j+1][i]*(1-b)*c,w3=m[j+1][r]*b*c;
 float alpha=w0+w1+w2+w3;float fade=id==3?1-smooth((y-723)/50.f)*smooth((x-1400)/30.f):1;
 if(alpha>0)img[y][x]=img[y][x]*(1-alpha*fade)+(l[j][i]*w0+l[j][r]*w1+l[j+1][i]*w2+l[j+1][r]*w3)*(a.light*fade);
 }
}
