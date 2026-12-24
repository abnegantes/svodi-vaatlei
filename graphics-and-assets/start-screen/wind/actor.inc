// Stage Nostrus from the first menu at the new mark before cloth simulation.
U original[H][W][3];
void stageActor(){
 const Path silhouette={{80,136},{78,121},{82,102},{80,95},{87,80},{101,69},{122,61},{139,66},{148,92},{150,109},{135,116},{134,122},{160,148},{167,188},{163,212},{167,232},{176,306},{183,380},{188,386},{181,394},{182,441},{163,444},{163,468},{132,465},{134,487},{143,496},{156,501},{156,509},{143,510},{139,516},{123,518},{105,515},{86,511},{85,503},{88,489},{87,459},{52,455},{38,426},{53,378},{62,300},{66,289},{61,282},{64,258},{74,252},{69,230},{79,204},{70,183},{76,165},{90,150}};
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
  if(!inside(silhouette,x,y))continue;
  auto p=original[300+y][690+x];auto dst=base[291+y][906+x];
  float a=y>454?1.f:smooth((34.f+p[0]-p[2])/12.f);
  for(int k=0;k<3;k++)dst[k]=mixf(dst[k],p[k],a);
 }
}
