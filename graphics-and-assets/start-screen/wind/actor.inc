// Stage Nostrus from the first menu at the new mark before cloth simulation.
U original[H][W][3];
void stageActor(){
 // The first illustration is sampled at native resolution, never from a previous encode.
 for(int y=0;y<H;y++)for(int x=1100;x<W;x++){
  float side=smooth((x-1115.f-42*smooth((y-680)/75.f))/72.f);
  float a=side*(1-smooth((y-817)/85.f));
  auto p=original[min(y+15,H-1)][x-13];
  for(int c=0;c<3;c++)base[y][x][c]=mixf(base[y][x][c],p[c],a);
 }
 const Path silhouette={{80,136},{82,114},{78,105},{85,84},{100,69},{122,61},{132,66},{136,79},{144,89},{142,93},{148,105},{143,111},{135,116},{134,122},{145,137},{155,166},{165,191},{161,211},{166,233},{174,298},{185,380},{187,385},{181,391},{182,437},{166,435},{161,451},{144,453},{143,459},{126,461},{127,476},{130,490},{143,496},{156,501},{156,507},{150,510},{139,510},{136,516},{122,518},{105,515},{86,508},{85,503},{88,489},{89,458},{79,459},{68,453},{56,451},{58,436},{51,436},{42,426},{53,378},{62,300},{66,289},{62,282},{66,264},{75,244},{73,230},{79,204},{71,178},{78,165},{87,151}};
 // Remove the previous silhouette from the stage before placing the actor.
 vector<int> holes;
 for(int y=54;y<495;y++)for(int x=46;x<199;x++){
   auto row=base[300+y]+900;
   bool covered=false;
   for(int a=-3;a<=3;a++)for(int b=-3;b<=3;b++){
    auto p=base[300+y+a][900+x+b];
    if(p[2]-p[0]<32 && (y<447|| (x>84&&x<171)))covered=true;
   }
   if(covered)holes.push_back((300+y)*W+900+x);
 }
 for(int n=0;n<700;n++)for(int i:holes){
   int x=i%W,y=i/W;
   for(int k=0;k<3;k++)base[y][x][k]=(base[y-1][x][k]+base[y+1][x][k]+base[y][x-1][k]+base[y][x+1][k]+(n%2?1:3))/4;
 }
 for(int y=0;y<540;y++)for(int x=0;x<217;x++){
  float coverage=0;
  for(float i:{-.35f,.35f})for(float j:{-.35f,.35f})coverage+=.25f*inside(silhouette,x+i,y+j);
  if(!coverage)continue;
  auto p=original[300+y][690+x];auto dst=base[291+y][906+x];
  float a=coverage*(y>385?1.f:smooth((40.f+p[0]-p[2])/14.f));
  for(int k=0;k<3;k++)dst[k]=mixf(dst[k],p[k],a);
 }
}
