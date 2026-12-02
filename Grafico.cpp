#include "raylib.h"
#include "Archivos.h"
#include "Draft.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <string>
#include <vector>
#include <exception>
using namespace std;
static const Color bg={12,20,34,255}, panel={24,37,54,255}, ink={231,240,249,255}, muted={150,171,190,255}, accent={45,211,148,255};
static void txt(string s,int x,int y,int size=20,Color c=ink){DrawText(s.c_str(),x,y,size,c);}
static string cut(string s,int width,int size=18){while(!s.empty()&&MeasureText(s.c_str(),size)>width)s.pop_back();return s;}
static Sound clickSound, goalSound, whistleSound; static bool audio=false, soundOn=true;
static Sound tone(float hz,float seconds){vector<short> data(size_t(44100*seconds));for(size_t i=0;i<data.size();++i){float t=float(i)/44100;data[i]=short(8500*sin(2*PI*hz*t)*(1-t/seconds));}Wave w={unsigned(data.size()),44100,16,1,data.data()};return LoadSoundFromWave(w);}
static void play(Sound s){if(audio&&soundOn)PlaySound(s);}
static bool button(string s,int x,int y,int w,int h,bool selected=false){Rectangle r={float(x),float(y),float(w),float(h)};bool hover=CheckCollisionPointRec(GetMousePosition(),r);DrawRectangleRounded(r,.22f,8,selected?accent:hover?Color{49,73,93,255}:panel);txt(cut(s,w-20),x+12,y+(h-18)/2,18,selected?bg:ink);if(hover&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){play(clickSound);return true;}return false;}
static string lower(string s){for(char&c:s)c=char(tolower((unsigned char)c));return s;}
static void pitch(int x,int y,int w,int h){for(int i=0;i<10;i++)DrawRectangle(x+i*w/10,y,w/10+1,h,i%2?Color{27,112,76,255}:Color{31,126,83,255});DrawRectangleLines(x,y,w,h,RAYWHITE);DrawLine(x+w/2,y,x+w/2,y+h,RAYWHITE);DrawCircleLines(x+w/2,y+h/2,h*.15f,RAYWHITE);DrawRectangleLines(x,y+h/4,w/6,h/2,RAYWHITE);DrawRectangleLines(x+w-w/6,y+h/4,w/6,h/2,RAYWHITE);DrawRectangleLines(x-12,y+h/2-35,12,70,RAYWHITE);DrawRectangleLines(x+w,y+h/2-35,12,70,RAYWHITE);}
static Vector2 spot(int i,int x,int y,int w,int h,bool away=false){static const float xs[]={.08f,.25f,.25f,.25f,.25f,.43f,.53f,.62f,.78f,.85f,.78f};static const float ys[]={.5f,.12f,.88f,.38f,.62f,.5f,.32f,.68f,.15f,.5f,.85f};float a=xs[i%11];return {x+w*(away?1-a:a),y+h*ys[i%11]};}
// Tactical replay: all players react to possession, ball position and phase.
struct ReplayMove { int side, from, to; bool shot, goal; float duration; };
struct Replay {
 vector<ReplayMove> moves; size_t index=0; float time=0; int left=0,right=0; bool done=false;
 Vector2 players[2][11]{}, velocity[2][11]{}, ball{}, origin{};
 static Vector2 mix(Vector2 a,Vector2 b,float t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};}
 static float distance(Vector2 a,Vector2 b){return hypot(a.x-b.x,a.y-b.y);}
 static Vector2 bound(Vector2 p){return {clamp(p.x,295.f,1215.f),clamp(p.y,170.f,670.f)};}
 void reset(const Partido& m,mt19937& rng){
  moves.clear();index=0;time=0;left=right=0;done=false;
  vector<pair<int,bool>> attacks;
  for(int i=0;i<m.gl;i++)attacks.push_back({0,true});
  for(int i=0;i<m.gv;i++)attacks.push_back({1,true});
  for(int i=0;i<10;i++)attacks.push_back({i%2,false});
  shuffle(attacks.begin(),attacks.end(),rng);
  for(auto a:attacks){
   int s=a.first,w=uniform_int_distribution<int>(0,1)(rng)?8:10;
   int d=w==8?1:2,mid=w==8?6:7;
   moves.push_back({s,0,d,false,false,1.15f});
   moves.push_back({s,d,5,false,false,1.15f});
   moves.push_back({s,5,mid,false,false,1.05f});
   moves.push_back({s,mid,w,false,false,1.25f});
   moves.push_back({s,w,9,false,false,1.25f});
   moves.push_back({s,9,0,true,a.second,1.45f});
  }
  for(int a=0;a<2;a++)for(int i=0;i<11;i++){players[a][i]=spot(i,280,155,950,530,a!=0);if(i==0)players[a][i]={a?1215.f:295.f,420.f};velocity[a][i]={0,0};}
  ball=origin=players[moves[0].side][moves[0].from];
 }
 float minute()const{return done?90.f:90.f*(float(index)+time/moves[index].duration)/float(moves.size());}
 void update(float dt){
  if(done)return;
  auto m=moves[index];time+=dt;float t=clamp(time/m.duration,0.f,1.f);
  float dir=m.side?-1.f:1.f;
  int phase=int(index%6);
  float progress=clamp((ball.x-755.f)*dir/475.f,-1.f,1.f);
  // Choose two nearby pressers, rather than hard-coding a single defender.
  int press1=-1,press2=-1;float best=1e9f,second=1e9f;
  for(int i=1;i<11;i++){float d=distance(players[1-m.side][i],ball);
   if(d<best){second=best;press2=press1;best=d;press1=i;}
   else if(d<second){second=d;press2=i;}
  }
  for(int a=0;a<2;a++)for(int i=0;i<11;i++){
   bool attack=a==m.side;float own=a?-1.f:1.f;
   Vector2 base=spot(i,280,155,950,530,a!=0);
   Vector2 target=base;
   if(i==0){
    target.x=(a?1230.f:280.f)+own*(attack?32.f:14.f);
    target.y=420.f+clamp((ball.y-420.f)*.18f,-29.f,29.f);
    if(!attack&&m.shot&&!m.goal)target.y=420.f+clamp((ball.y-420.f)*.25f,-32.f,32.f);
   }else{
    float line=i<=4?0.f:i<=7?1.f:2.f;
    float shift=attack?(55.f+phase*14.f+progress*45.f):(35.f+progress*100.f);
    target.x+=dir*shift;
    target.y=420.f+(base.y-420.f)*(attack?1.04f:.72f)+(ball.y-420.f)*(attack?.18f:.32f);
    float wave=sin(float(index)*.85f+t*3.14f+i*1.7f);
    target.x+=own*wave*(attack?30.f+line*8.f:14.f);
    target.y+=wave*(attack?24.f:12.f);
    if(attack&&i==m.from){target.x=players[a][i].x+dir*45.f;target.y=players[a][i].y+(420.f-players[a][i].y)*.15f;}
    if(attack&&!m.shot&&i==m.to){target.x+=dir*42.f;target.y+=(base.y<420.f?-18.f:18.f);}
    if(!attack&&i==press1){target={ball.x+dir*24.f,ball.y+12.f};}
    if(!attack&&i==press2){target={ball.x+dir*65.f,ball.y+(players[a][i].y<ball.y?-48.f:48.f)};}
    // Keep teammates apart while preserving their tactical roles.
    for(int j=1;j<11;j++)if(j!=i){float dx=players[a][i].x-players[a][j].x,dy=players[a][i].y-players[a][j].y;float d=hypot(dx,dy);if(d>0.1f&&d<38.f){target.x+=dx/d*(38.f-d);target.y+=dy/d*(38.f-d);}}
   }
   // Limit outfield runs by role; the keeper stays on his goal line.
   if(i!=0){float depth=(target.x-280.f)/950.f;if(a)depth=1.f-depth;float low=i<=4?.10f:i<=7?.23f:.38f;float high=i<=4?.65f:i<=7?.76f:.84f;depth=clamp(depth,low,high);target.x=280.f+950.f*(a?1.f-depth:depth);}
   target=bound(target);
   Vector2 delta={target.x-players[a][i].x,target.y-players[a][i].y};
   float d=hypot(delta.x,delta.y),speed=min(d*3.f,i==0?85.f:145.f);
   Vector2 desired=d>.01f?Vector2{delta.x/d*speed,delta.y/d*speed}:Vector2{0,0};
   velocity[a][i]=mix(velocity[a][i],desired,min(1.f,dt*5.f));
   players[a][i]=bound({players[a][i].x+velocity[a][i].x*dt,players[a][i].y+velocity[a][i].y*dt});
  }
  Vector2 carrier=players[m.side][m.from];
  if(t<.35f){ball={carrier.x+dir*10.f,carrier.y};origin=ball;}
  else{
   Vector2 target=m.shot?(m.goal?Vector2{m.side?275.f:1235.f,420.f}:players[1-m.side][0]):players[m.side][m.to];
   ball=mix(origin,target,clamp((t-.35f)/.65f,0.f,1.f));
  }
  if(t>=1.f){
   if(m.shot&&m.goal){if(m.side)right++;else left++;play(goalSound);}
   index++;time=0;
   if(index>=moves.size()){done=true;return;}
   auto next=moves[index];
   if(m.shot)ball=players[next.side][next.from];
   origin=ball;
  }
 }
 string label()const{if(done)return "FINAL DEL PARTIDO";auto m=moves[index];if(m.shot)return m.goal?"Disparo a porteria":"Disparo / parada";const char* labels[]={"Salida desde atras","Apoyo defensivo","Circulacion en el medio","Ataque por banda","Pase al delantero","Disparo"};return labels[index%6];}
};
int main(){InitWindow(1280,800,"Football Manager 2D");SetTargetFPS(60);InitAudioDevice();audio=IsAudioDeviceReady();if(audio){clickSound=tone(520,.09f);goalSound=tone(880,.65f);whistleSound=tone(1500,.25f);}mt19937 rng(random_device{}());Liga l("Premier League");bool active=false,playing=false;int page=0,selected=-1,rival=0,history=0,scroll=0;string name,status;float elapsed=0;int shownL=0,shownR=0;Partido match{};vector<pair<float,bool>> events;size_t eventIndex=0;Replay replay;bool running=true;SetExitKey(KEY_NULL);
while(running&&!WindowShouldClose()){BeginDrawing();ClearBackground(bg);try{
if(!active){txt("FOOTBALL",90,100,72,accent);txt("MANAGER 2D",90,180,72);txt("Construye tu club. Domina la liga.",94,280,26,muted);pitch(720,120,480,530);for(int i=0;i<11;i++){DrawCircleV(spot(i,720,120,480,530),9,accent);DrawCircleV(spot(i,720,120,480,530,true),9,SKYBLUE);}txt("Nombre de tu club",95,360,22);DrawRectangle(95,400,510,54,panel);int c;while((c=GetCharPressed())>0)if(c>=32&&c<127&&name.size()<30)name+=char(c);if(IsKeyPressed(KEY_BACKSPACE)&&!name.empty())name.pop_back();txt(name.empty()?"Escribe aqui...":name,110,417,22,name.empty()?muted:ink);if(button("Nueva partida",95,480,510,52)){if(name.find_first_not_of(' ')==string::npos)status="Escribe un nombre de club.";else{Liga fresh=cargarBase();bool valid=true;for(auto&e:fresh.teams)if(lower(e.obtenerNombre())==lower(name))valid=false;if(!valid)status="Ese club ya existe.";else{fresh.usuario=int(fresh.teams.size());fresh.agregarEquipo(crearDraft(name,cargarDraft(),rng));fresh.generarCalendario();l=move(fresh);active=true;page=1;status="Draft completado: 22 jugadores.";}}}if(button("Cargar partida",95,545,510,52)){l=cargar(rng);active=true;page=0;status="Partida cargada.";}if(button("Salir",95,610,510,45))running=false;txt(cut(status,600),95,680,18,accent);
}else{auto&e=l.teams.at(l.usuario);DrawRectangle(0,0,230,800,panel);txt("FM / 2D",20,22,32,accent);txt(cut(e.obtenerNombre(),190),20,68,18);vector<string> tabs={"Inicio","Plantilla / tactica","Clasificacion","Calendario","Goleadores","Asistencias","Clubes rivales","Partido 2D"};for(int i=0;i<int(tabs.size());++i)if(button(tabs[i],12,112+i*49,206,43,page==i)){if(!playing){page=i;scroll=0;selected=-1;}}if(button("Guardar partida",12,530,206,43)&&!playing){guardar(l,rng);status="Partida guardada.";}if(button(soundOn?"Sonido: ON":"Sonido: OFF",12,580,206,43))soundOn=!soundOn;if(button("Menu principal",12,630,206,43)&&!playing){active=false;status="";}txt("Jornada "+to_string(l.jornada)+" / "+to_string(l.calendario.size()),20,735,18,muted);txt(tabs[page],255,25,32);txt(cut(status,990),255,765,18,accent);
if(page==0){auto order=l.clasificacion();int rank=int(find(order.begin(),order.end(),l.usuario)-order.begin())+1;txt("Tu club",270,100,22,muted);txt(e.obtenerNombre(),270,140,42);vector<pair<string,string>> cards={{"POSICION",to_string(rank)},{"PUNTOS",to_string(e.puntos())},{"VICTORIAS",to_string(e.pg)},{"GOLES",to_string(e.gf)}};for(int i=0;i<4;i++){int x=270+i*245;DrawRectangle(x,220,225,120,panel);txt(cards[i].first,x+15,235,18,muted);txt(cards[i].second,x+15,270,42,accent);}e.calcularPromedios();txt("Ataque "+to_string(int(e.obtenerAtaque()))+"   Medio "+to_string(int(e.obtenerMediocampo()))+"   Defensa "+to_string(int(e.obtenerDefensa())),270,375,25);if(l.jornada<l.calendario.size()){for(auto p:l.calendario[l.jornada])if(p.local==l.usuario||p.visitante==l.usuario)txt("Proximo: "+l.teams[p.local].obtenerNombre()+" vs "+l.teams[p.visitante].obtenerNombre(),270,440,24);if(button("Ir al partido",270,510,350,58))page=7;if(button("Simular temporada completa",270,585,350,58)){while(l.avanzar(rng)){}status="Temporada finalizada.";page=2;}}else txt("Campeon: "+l.teams[order[0]].obtenerNombre(),270,460,32,accent);}
if(page==1){pitch(270,110,520,610);for(int i=0;i<int(e.titulares.size())&&i<11;i++){auto&j=e.player[e.titulares[i]];auto p=spot(i,270,110,520,610);DrawCircleV(p,19,accent);txt(to_string(j.media),int(p.x)-12,int(p.y)-9,18,bg);txt(cut(j.name,110,14),int(p.x)-45,int(p.y)+23,14);}txt("Selecciona titular y suplente de igual posicion",810,82,16,muted);for(int i=0;i<int(e.player.size());++i){auto&j=e.player[i];bool t=find(e.titulares.begin(),e.titulares.end(),i)!=e.titulares.end();if(button(string(t?"T  ":"S  ")+j.posicion+"  "+j.name+"  "+to_string(j.media),810,110+i*28,445,26,selected==i)){if(t)selected=i;else if(selected>=0){status=e.cambiar(selected,i)?"Cambio realizado.":"Posicion incompatible.";selected=-1;}else status="Selecciona primero un titular.";}}}
if(page==2){txt("#    CLUB",270,90,20,muted);const char* headers[]={"PJ","PG","PE","PP","GF","GC","DG","PTS"};for(int k=0;k<8;k++)txt(headers[k],680+k*70,90,18,muted);int n=0;for(int id:l.clasificacion()){auto&t=l.teams[id];int y=120+n*30;DrawRectangle(260,y,990,28,id==l.usuario?Color{20,86,69,255}:n%2?panel:bg);txt(to_string(n+1),270,y+5,18);txt(cut(t.obtenerNombre(),350),315,y+5,18);int vals[]={t.pj,t.pg,t.pe,t.pp,t.gf,t.gc,t.gf-t.gc,t.puntos()};for(int k=0;k<8;k++)txt(to_string(vals[k]),680+k*70,y+5,18,k==7?accent:ink);n++;}}
if(page==3){if(button("Anterior",270,85,140,40)&&history>0)--history;if(button("Siguiente",430,85,140,40)&&history+1<int(l.calendario.size()))++history;if(button("Actual",590,85,140,40))history=min(int(l.jornada),int(l.calendario.size())-1);txt("Jornada "+to_string(history+1),780,95,24);int i=0;for(auto p:l.calendario.at(history)){int y=150+i++*53;DrawRectangle(270,y,970,46,panel);txt(l.teams[p.local].obtenerNombre(),290,y+12,20);txt(p.gl<0?"vs":to_string(p.gl)+" - "+to_string(p.gv),720,y+12,22,accent);txt(l.teams[p.visitante].obtenerNombre(),830,y+12,20);}}
if(page==4||page==5){vector<const Jugador*> v;for(auto&t:l.teams)for(auto&j:t.player)v.push_back(&j);sort(v.begin(),v.end(),[&](auto a,auto b){return (page==4?a->goals:a->assists)>(page==4?b->goals:b->assists);});for(int i=0;i<15&&i<int(v.size());++i){int y=95+i*42;DrawRectangle(270,y,970,38,i%2?panel:bg);txt(to_string(i+1),280,y+9,18,muted);txt(v[i]->name,330,y+9);txt(v[i]->team,750,y+9,20,muted);txt(to_string(page==4?v[i]->goals:v[i]->assists),1170,y+9,22,accent);}}
if(page==6){for(int i=0;i<int(l.teams.size());++i)if(button(l.teams[i].obtenerNombre(),260,85+i*32,300,30,rival==i)){rival=i;scroll=0;}auto&t=l.teams.at(rival);txt(t.obtenerNombre(),590,85,26);scroll=clamp(scroll-int(GetMouseWheelMove())*3,0,max(0,int(t.player.size())-20));for(int i=scroll;i<int(t.player.size())&&i<scroll+20;++i){auto&j=t.player[i];txt(j.posicion+"   "+j.name+"   "+to_string(j.media),590,130+(i-scroll)*30,20);}}
if(page==7){if(!playing){if(l.jornada<l.calendario.size()){for(auto p:l.calendario[l.jornada])if(p.local==l.usuario||p.visitante==l.usuario)match=p;txt(l.teams[match.local].obtenerNombre()+" vs "+l.teams[match.visitante].obtenerNombre(),270,100,28);if(button("Jugar jornada",270,155,240,50)){size_t j=l.jornada;l.avanzar(rng);for(auto p:l.calendario[j])if(p.local==l.usuario||p.visitante==l.usuario)match=p;replay.reset(match,rng);playing=true;play(whistleSound);}}else txt("Temporada finalizada",270,100,28,accent);if(l.jornada>0){txt("Ultima jornada",270,245,24);int i=0;for(auto p:l.calendario[l.jornada-1])txt(l.teams[p.local].obtenerNombre()+"   "+to_string(p.gl)+" - "+to_string(p.gv)+"   "+l.teams[p.visitante].obtenerNombre(),270,285+i++*40,20);}}else{replay.update(min(GetFrameTime(),.05f));txt(l.teams[match.local].obtenerNombre()+"   "+to_string(replay.left)+" - "+to_string(replay.right)+"   "+l.teams[match.visitante].obtenerNombre(),270,85,28);txt(to_string(int(replay.minute()))+" min",1100,85,24,accent);pitch(280,155,950,530);for(int a=0;a<2;a++)for(int i=0;i<11;i++){auto p=replay.players[a][i];Color jersey=a?Color{235,94,100,255}:SKYBLUE;DrawCircleV({p.x+3,p.y+4},15,Color{0,0,0,70});DrawCircleV(p,14,jersey);DrawCircleLines(int(p.x),int(p.y),14,WHITE);string number=to_string(i+1);txt(number,int(p.x)-MeasureText(number.c_str(),14)/2,int(p.y)-7,14,bg);}DrawCircleV(replay.ball,7,WHITE);DrawCircleLines(int(replay.ball.x),int(replay.ball.y),7,DARKGRAY);txt(replay.label(),540,711,20,accent);bool skip=button("Saltar animacion",270,700,230,45);if(skip||replay.done){playing=false;play(whistleSound);status="Final: "+to_string(match.gl)+" - "+to_string(match.gv);}}}
}
}catch(const exception& ex){status=ex.what();playing=false;txt(cut(status,1000),250,735,18,ORANGE);}EndDrawing();}if(audio){UnloadSound(clickSound);UnloadSound(goalSound);UnloadSound(whistleSound);CloseAudioDevice();}CloseWindow();}
