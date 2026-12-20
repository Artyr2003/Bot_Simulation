#include "BotSoA.h"
int main(){ World w(20,20); Bot b(10,10,500,500,0); b.fillIntellect(9); w.setBotId(10,10,0); BotSoA p; p.push_back(b); std::mt19937 r(1); int id=1; const int m[13]={0,0,0,0,0,1,2,3,4,5,6,7,8}; p.simulateTurn(w,r,id,m); return p.size()==0; }
