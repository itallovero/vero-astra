#include "base.hpp"
#include "render.hpp"
#include "world.hpp"
#include "vehicles.hpp"
#include "people.hpp"
#include "game.hpp"
#include "play.hpp"
#include "ui.hpp"
#include "../tests/check.hpp"

double before=0;
int captureFrame=0;
string shot;
bool autoBench=false;
void audio(){
 float tone=48+abs(g.ride().speed())*2,volume=(mute||g.menu!=Play)?0.f:g.driving<0?.0f:.062f;
 float effect=mute?0:g.sound;
#ifdef __EMSCRIPTEN__
 EM_ASM({if(window.citySound)window.citySound($0,$1,$2)},tone,volume,effect);
#elif defined(_WIN32)
 static HWAVEOUT device=nullptr;static WAVEHDR waves[5]{};static short samples[5][1536];static float phase=0;static Rand rand{7852};
 if(!device){
  WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,24000,48000,2,16,0};
  if(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)return;
 }
 for(int j=0;j<5;j++){
  auto& h=waves[j];if(h.dwFlags&WHDR_INQUEUE)continue;
  if(!h.lpData){h.lpData=(LPSTR)samples[j];h.dwBufferLength=sizeof(samples[j]);waveOutPrepareHeader(device,&h,sizeof(h));}
  for(auto& sample:samples[j]){
   phase=fmodf(phase+tone*tau/24000,tau);sample=short(31000*(volume*(sinf(phase)+.4f*sinf(2*phase))+.073f*effect*rand.f(-1,1)));
  }
  waveOutWrite(device,&h,sizeof(h));
 }
#else
 (void)tone;(void)volume;(void)effect;
#endif
}
void step(){
 glfwPollEvents();
#ifdef __EMSCRIPTEN__
 int w=EM_ASM_INT({return Math.max(320,innerWidth)}),h=EM_ASM_INT({return Math.max(180,innerHeight)});
 if(w!=W||h!=H){W=w;H=h;glfwSetWindowSize(window,W,H);}
#else
 glfwGetFramebufferSize(window,&W,&H);if(!W||!H){glfwWaitEventsTimeout(.12);return;}
#endif
 double now=glfwGetTime(),diff=max(.0001,now-before);
 if(!web&&fpsCap&&diff<1./fpsCap){this_thread::sleep_for(chrono::duration<double>(1./fpsCap-diff));now=glfwGetTime();diff=now-before;}
 before=now;
 float dt=min(.125,double(diff));static double elapsed=0;static int ticks=0;
 elapsed+=diff;ticks++;
 if(elapsed>.83){
  fps=ticks/elapsed;ticks=0;elapsed=0;
  if(adaptive&&g.menu==Play&&!bench.running&&!autoBench){
   if(fps<37)scaleRes=max(.42f,scaleRes*.92f);else if(fps>57)scaleRes=min(1.f,scaleRes+.03f);
  }
 }
 ui.begin();
 bool playing=g.menu==Play;
 mainKeys();
 bool want=g.menu==Play&&!bench.running;
 if(!web)pointer(want);
#ifdef __EMSCRIPTEN__
 if(!want&&captured)pointer(false);
 if(want&&!captured&&click){pointer(true);click=false;}
#endif
 if(g.menu==Play){
  if(playing&&!bench.running){
   float turn=float(dx)*.00238f*sensitivity+(down(GLFW_KEY_RIGHT)-down(GLFW_KEY_LEFT))*dt*1.92f;
   if(g.driving>=0){g.orbit+=turn;if(turn!=0)g.autoCam=1.28f;}else g.yaw+=turn;
   g.tilt=clamp(g.tilt-float(dy)*.00212f*sensitivity+(down(GLFW_KEY_UP)-down(GLFW_KEY_DOWN))*dt,-.93f,.72f);
  }
  int n=max(1,int(ceil(dt*60*physics)));
  for(int i=0;i<n;i++)g.tick(dt/n);
 }else g.notifyT-=dt;
 if(bench.running)bench.update(now);
 drawGame();overlay();ui.finish();audio();
 if(!web&&captureFrame>0&&!--captureFrame){
  vector<unsigned char> a(W*H*4);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,a.data());
  ofstream out(shot+".ppm",ios::binary);out<<"P6\n"<<W<<" "<<H<<"\n255\n";for(int y=H-1;y>=0;y--)for(int x=0;x<W;x++)out.write((char*)a.data()+4*(x+y*W),3);
  glfwSetWindowShouldClose(window,true);
 }
 glfwSwapBuffers(window);
#ifdef __EMSCRIPTEN__
 EM_ASM({if(window.cityReady)window.cityReady();});
#endif
 if(autoBench&&!bench.running)glfwSetWindowShouldClose(window,true);
 fill(begin(tap),end(tap),false);click=false;dx=dy=0;
}
void keys(GLFWwindow*,int key,int,int action,int){
 if(key>=0&&key<512){held[key]=action!=GLFW_RELEASE;if(action==GLFW_PRESS)tap[key]=true;}
}
void mouse(GLFWwindow*,double x,double y){
 if(!web||!captured){dx+=x-mx;dy+=y-my;}mx=x;my=y;
}
void button(GLFWwindow*,int k,int action,int){
 if(k==0&&action==GLFW_PRESS){
  if(web&&g.menu==Play&&!captured){
   pointer(true);return;
  }
  click=true;
 }
}
int main(int argc,char**argv){
 string mode=argc>1?argv[1]:"";
 if(mode=="--test"){/* Collision walls used by the headless tests. */
  wall(33,0,2,1330);wall(-150,-648,370,4);return runTests();}
 if(!glfwInit())return 1;
#ifndef __EMSCRIPTEN__
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
#else
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
 W=EM_ASM_INT({return innerWidth});H=EM_ASM_INT({return innerHeight});
#endif
 if(mode=="--shot"){shot=argv[2];captureFrame=10;W=1600;H=900;}
 window=glfwCreateWindow(W,H,"VERO CITY    /    ASTRA",nullptr,nullptr);
 if(!window){
#ifdef _WIN32
 MessageBoxA(nullptr,"OpenGL 3.3 indisponivel. Verifique o driver de video.","VERO CITY",MB_OK);
#endif
 return 1;
 }
 glfwMakeContextCurrent(window);glfwSwapInterval(1);glfwSetKeyCallback(window,keys);
 glfwSetCursorPosCallback(window,mouse);glfwSetMouseButtonCallback(window,button);
 glfwSetWindowFocusCallback(window,[](GLFWwindow*,int focused){
  if(!focused&&!bench.running){fill(begin(held),end(held),false);if(g.menu==Play)g.panel(Pause);g.save();}
 });
 initGL();hardware();
#ifdef __EMSCRIPTEN__
 EM_ASM({window.progressVC(.71)});
 emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT,nullptr,0,[](int,const EmscriptenMouseEvent*e,void*)->bool{
  if(captured){dx+=e->movementX;dy+=e->movementY;}return false;
 });
 emscripten_set_pointerlockchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT,nullptr,0,[](int,const EmscriptenPointerlockChangeEvent* e,void*)->bool{
  if(!e->isActive&&captured){captured=false;if(g.menu==Play&&!bench.running)g.panel(Pause);}return false;
 });
#endif
 buildWorld();g.init();
 if(mode.empty())g.load();else g.saving=false;
 if(mode=="--bench"){applyPreset(atoi(argv[2]));autoBench=true;bench.startRun();}
 if(mode=="--shot"){
  applyPreset(3);g.wetLock=true;
  if(shot=="cockpit"){g.first=true;g.p=g.ride().p;g.driving=0;g.tilt=-.24;}
  if(shot=="drive"){g.p=g.cars[1].p;g.driving=g.last=1;g.cars[1].v={0,-19};g.hour=17.8;}
  if(shot=="rain"){g.wet=g.rain=1;g.hour=19;g.p={-5,38};g.yaw=-.26;}
  if(shot=="inside"){g.p={-15,25};g.yaw=-1.38;g.tilt=-.079;}
  if(shot=="pier"){g.p={10,-37};g.yaw=.64;g.tilt=-.035;}
  if(shot=="front"){g.p={9.33,43.7};g.yaw=-2.61;g.tilt=-.18;g.first=true;}
 }
 dx=dy=0;before=glfwGetTime();printf("READY\n");fflush(stdout);
#ifdef __EMSCRIPTEN__
 EM_ASM({window.progressVC(.94)});
 emscripten_set_main_loop(step,0,true);
#else
 while(!glfwWindowShouldClose(window))step();
 g.save();glfwTerminate();
#endif
 return 0;
}
