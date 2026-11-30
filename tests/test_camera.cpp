#include "exploration/camera.h"
#include <cmath>
#include <cstdio>

static bool near(float a, float b, float e=0.01f){return std::abs(a-b)<e;}
static int fail(const char* message){std::fprintf(stderr,"camera: %s\n",message);return 1;}
int main(){
 vz::ExplorationCamera c;c.configure(1280,720,320,180);c.reset(640,360);
 if(!near(c.x(),480)||!near(c.y(),270))return fail("initial camera positioning");
 c.update(690,380,1.f);if(!near(c.x(),480)||!near(c.y(),270))return fail("motion inside central dead zone");
 c.update(740,360,1.f/60);if(!(c.x()>480&&c.x()<528.8f))return fail("smooth movement outside dead zone");
 auto a=c,b=c;for(int i=0;i<60;i++)a.update(800,360,1.f/60);for(int i=0;i<30;i++)b.update(800,360,1.f/30);
 if(!near(a.x(),b.x(),0.002f))return fail("frame-rate-independent following");
 for(int i=0;i<300;i++)c.update(5000,3000,1.f/60);
 if(c.x()>960||c.y()>540||!near(c.x(),960,0.01f)||!near(c.y(),540,0.01f))return fail("right/bottom bounds");
 for(int i=0;i<300;i++)c.update(-100,-100,1.f/60);
 if(c.x()<0||c.y()<0||!near(c.x(),0,0.01f)||!near(c.y(),0,0.01f))return fail("left/top bounds");
 c.configure(200,100,320,180);c.update(25,25,0);
 if(!near(c.x(),-60)||!near(c.y(),-40))return fail("small rooms stay centered");
 c.configure(1280,720,160,90);c.reset(640,360);
 if(!near(c.x(),560)||!near(c.y(),315))return fail("zoom changes world viewport");
 std::puts("camera dead zone, easing, bounds, centering and zoom verified");return 0;
}
