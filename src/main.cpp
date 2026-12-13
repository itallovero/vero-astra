#include "base.hpp"
#include "render.hpp"
#include "world.hpp"
#include "vehicles.hpp"
#include "people.hpp"
#include "game.hpp"
int main(){
 if(!glfwInit())return 1;
 window=glfwCreateWindow(W,H,"VERO CITY",nullptr,nullptr);glfwMakeContextCurrent(window);initGL();
 buildWorld();frame.eye={8.46,1.78,54};frame.target={7,1.43,48};frame.day=.88;frame.t=10;frame.wet=.94;frame.sun=normalize(V(.11,.11,-1));frame.lights=Q(0);frame.rain=0;applyPreset(3);Mesh b;Batch cars;carMesh(b,makeCar(0,{6,49},3.14159f),true);carMesh(b,makeCar(1,{-1,46},2.98f),true);cars.upload(b);for(int k=0;k<12;k++){streamWorld();frame.paint([&](int pass){drawWorld(pass);cars.draw();});glfwSwapBuffers(window);}glFinish();printf("%f\n",glfwGetTime());fflush(stdout);this_thread::sleep_for(chrono::seconds(6));
 return 0;
}
