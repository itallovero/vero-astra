#include "base.hpp"
#include "render.hpp"
int main(){
 if(!glfwInit())return 1;
 window=glfwCreateWindow(W,H,"VERO CITY",nullptr,nullptr);glfwMakeContextCurrent(window);initGL();
 return 0;
}
