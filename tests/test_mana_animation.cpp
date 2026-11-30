#include "exploration/mana_animation.h"
#include <cstdio>

int main(){
 const float cycle=6.f/14.f;
 const std::vector<int> front{48,49,50},up{52,53,54},side{64,66,67,69};
 const std::vector<int> full{64,65,66,67,68,69};
 for(size_t i=0;i<front.size();++i){float t=(float(i)+0.25f)*cycle/front.size();if(vz::manaWalkFrame(front,t,cycle)!=front[i]||vz::manaWalkFrame(up,t,cycle)!=up[i])return 1;}
 for(size_t i=0;i<side.size();++i){float t=(float(i)+0.25f)*cycle/side.size();if(vz::manaWalkFrame(side,t,cycle)!=side[i])return 2;}
 if(vz::manaWalkFrame(front,0,cycle)!=vz::manaWalkFrame(front,cycle,cycle))return 3;
 for(size_t i=0;i<full.size();++i){float t=(float(i)+0.25f)*cycle/full.size();if(vz::manaWalkFrame(full,t,cycle)!=full[i])return 4;}
 if(vz::manaWalkFrame({},1,cycle)!=0||vz::manaWalkFrame(front,1,0)!=0)return 5;
 std::puts("reduced and restored frames preserve walk cycle duration");return 0;
}
