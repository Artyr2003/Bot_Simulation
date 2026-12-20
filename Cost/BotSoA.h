#pragma once
// Полноценная SoA-модель: инструкции выполняются прямо над колонками данных.
// ID бота совпадает с индексом слота; все поля имеют одинаковую длину.
#include <array>
#include <algorithm>
#include <cstdint>
#include <random>
#include <vector>
#include <utility>
#include "World.h"

class BotSoA {
public:
    static constexpr int GENOME_SIZE = 64;
    static constexpr int MAX_MINERALS = 1000;
    static constexpr int REPRODUCE_THRESHOLD = 1000;
    static constexpr int REPRODUCE_COST = 200;
    static constexpr int MINERAL_SHIELD = 500;
    static constexpr int MAX_STEPS_PER_TURN = 256;
    static constexpr int DIET_PHOTO = 0, DIET_MINERAL = 1, DIET_PREDATION = 2;
    static constexpr int PHOTO_BASE[13] = {20,18,16,14,12,8,4,1,0,0,0,0,0};
    static constexpr int MINERAL_TABLE[13] = {0,0,0,0,0,1,2,3,4,5,6,7,8};
    struct Dir { int dx, dy; };
    static constexpr Dir DIRS[8] = {{0,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{1,-1}};

    // Hot state in separate arrays. Narrow integer types reduce memory traffic.
    std::vector<int32_t> x, y, energy, minerals;
    std::vector<std::array<uint8_t, GENOME_SIZE>> genome;
    std::vector<std::array<uint8_t, 3>> diet;
    std::vector<uint8_t> facing, pc, flags;
    std::vector<uint8_t> alive;
    // flags bits: 0 = actionStopsTurn, 1 = photoUsedThisTurn, 2 = turnEnded
    std::vector<size_t> order;

    size_t size() const { return x.size(); }
    bool isAlive(size_t i) const { return i < alive.size() && alive[i] != 0; }
    int getEnergy(size_t i) const { return energy[i]; }
    int getMinerals(size_t i) const { return minerals[i]; }
    int getX(size_t i) const { return x[i]; }
    int getY(size_t i) const { return y[i]; }
    int getDiet(size_t i, int d) const { return diet[i][d]; }
    void reserve(size_t n) { x.reserve(n); y.reserve(n); energy.reserve(n); minerals.reserve(n); genome.reserve(n); diet.reserve(n); facing.reserve(n); pc.reserve(n); flags.reserve(n); alive.reserve(n); order.reserve(n); }

    int addBot(int bx, int by, int e, int m, const std::array<uint8_t,GENOME_SIZE>* g=nullptr,
               const std::array<uint8_t,3>* d=nullptr, int dir=0) {
        const int id = static_cast<int>(size());
        x.push_back(bx); y.push_back(by); energy.push_back(std::max(0,e));
        minerals.push_back(std::clamp(m,0,MAX_MINERALS));
        genome.emplace_back(); genome.back().fill(0); if (g) genome.back()=*g;
        diet.emplace_back(); diet.back() = d ? *d : std::array<uint8_t,3>{33,33,34};
        facing.push_back(static_cast<uint8_t>(dir & 7)); pc.push_back(0);
        flags.push_back(1); alive.push_back(1);
        return id;
    }

    void kill(size_t i) { alive[i]=0; energy[i]=0; minerals[i]=0; }
    void addEnergy(size_t i, int v) { energy[i]=std::clamp(energy[i]+v,0,999); }
    void addMinerals(size_t i, int v) { minerals[i]=std::clamp(minerals[i]+v,0,MAX_MINERALS); }

    static int wrapX(int xx, int cols) { if(xx<0) return xx+cols; if(xx>=cols) return xx-cols; return xx; }
    static bool validY(int yy, int rows) { return yy>=0 && yy<rows; }
    static int cellId(World& w, int yy, int xx) { return w.getBotId(yy,xx); }

    void applyDiet(size_t i, int source, int gained) {
        int shift = gained < 10 ? 1 : gained/10;
        shift=std::min(shift,100-static_cast<int>(diet[i][source])); if(shift<=0) return;
        int a=(source+1)%3, b=(source+2)%3;
        if(diet[i][a] < diet[i][b]) std::swap(a,b);
        int rem=shift, denom=diet[i][a]+diet[i][source];
        int loss=denom>0 ? (shift*diet[i][a]+denom/2)/denom : 0;
        loss=std::min({loss,static_cast<int>(diet[i][a]),rem});
        diet[i][a]-=static_cast<uint8_t>(loss); rem-=loss;
        int loss2=std::min(rem,static_cast<int>(diet[i][b])); diet[i][b]-=static_cast<uint8_t>(loss2); rem-=loss2;
        if(rem>0){ int extra=std::min(rem,static_cast<int>(diet[i][a])); diet[i][a]-=static_cast<uint8_t>(extra); rem-=extra; }
        diet[i][source]=static_cast<uint8_t>(diet[i][source]+shift-rem);
        int sum=diet[i][0]+diet[i][1]+diet[i][2];
        if(sum!=100) diet[i][source]=static_cast<uint8_t>(std::clamp(static_cast<int>(diet[i][source])+100-sum,0,100));
    }

    bool relative(size_t a, size_t b) const {
        int diff=0; for(int k=0;k<GENOME_SIZE;++k) if(genome[a][k]!=genome[b][k] && ++diff>2) return false;
        return true;
    }
    int scan(size_t i, World& w) const {
        const int nx0=x[i], ny0=y[i], rows=w.getRows(), cols=w.getCols();
        const Dir d=DIRS[facing[i]]; int nx=wrapX(nx0+d.dx,cols), ny=ny0+d.dy;
        if(!validY(ny,rows)) return 1;
        int target=w.getBotId(ny,nx);
        if(target!=-1) return target==static_cast<int>(i) || !isAlive(target) || relative(i,static_cast<size_t>(target)) ? 4 : 3;
        return w.hasBiomass(ny,nx) ? 2 : 1;
    }
    bool findFree(size_t i, World& w, int& ox, int& oy) const {
        for(const Dir d: DIRS){ int nx=wrapX(x[i]+d.dx,w.getCols()), ny=y[i]+d.dy;
            if(validY(ny,w.getRows()) && w.getBotId(ny,nx)==-1 && !w.hasBiomass(ny,nx)){ox=nx;oy=ny;return true;} }
        return false;
    }
    void dieAtCell(size_t i, World& w) { w.setBiomass(y[i],x[i],true); w.clearCell(y[i],x[i]); kill(i); flags[i]|=4; }

    // Direct interpreter: no Bot objects and no per-instruction allocation.
    void execute(size_t i, World& w, std::mt19937& rng) {
        if(!alive[i]) return;
        int cmd=genome[i][pc[i]], next=genome[i][pc[i]==63?1:pc[i]+1];
        bool absolute=(next&1)!=0;
        auto advance=[&](int n=1){ int np=pc[i]+n; if(np>=64){np%=64;flags[i]|=4;} pc[i]=static_cast<uint8_t>(np); };
        switch(cmd>>3){
        case 0:{ int amount=std::min(125+125*cmd,minerals[i]); minerals[i]-=amount; int gain=amount*2; energy[i]+=gain; if(gain>0)applyDiet(i,DIET_MINERAL,gain); advance(); break; }
        case 1:{ if(!(flags[i]&2)){int seg=w.getSegment(y[i]); if(seg>=0&&seg<13){int base=PHOTO_BASE[seg], gain=base+(base*minerals[i])/1000;energy[i]+=gain;if(gain>0)applyDiet(i,DIET_PHOTO,gain);}flags[i]|=2;} advance();break; }
        case 2:{ facing[i]=static_cast<uint8_t>(absolute?((cmd-16)&7):((facing[i]+cmd)&7)); advance(scan(i,w)); break; }
        case 3:{ const Dir d=DIRS[facing[i]]; int nx=wrapX(x[i]+d.dx,w.getCols()),ny=y[i]+d.dy; bool stop=(flags[i]&1)!=0;
            if(!validY(ny,w.getRows())) {energy[i]=std::max(0,energy[i]-10);if(stop)flags[i]|=4;else advance();break;}
            int target=w.getBotId(ny,nx);
            if(target==-1){if(w.hasBiomass(ny,nx)){w.removeBiomass(ny,nx);energy[i]+=100;applyDiet(i,DIET_PREDATION,100);}else energy[i]=std::max(0,energy[i]-10);if(stop)flags[i]|=4;else advance();break;}
            size_t t=static_cast<size_t>(target);
            if(t>=size()||!alive[t]){energy[i]=std::max(0,energy[i]-10);if(stop)flags[i]|=4;else advance();break;}
            if(minerals[t]>=MINERAL_SHIELD){minerals[t]=0;energy[i]=std::max(0,energy[i]-10);if(stop)flags[i]|=4;else advance();break;}
            int gain=100+energy[t]/2;kill(t);w.clearCell(ny,nx);energy[i]+=gain;applyDiet(i,DIET_PREDATION,gain);if(stop)flags[i]|=4;else advance();break; }
        case 4:{ advance(cmd-31); break; }
        case 5:{ int off=cmd-40,di=absolute?off:((facing[i]+off)&7);const Dir d=DIRS[di];int nx=wrapX(x[i]+d.dx,w.getCols()),ny=y[i]+d.dy;
            if(validY(ny,w.getRows())&&w.getBotId(ny,nx)==-1&&!w.hasBiomass(ny,nx)){w.clearCell(y[i],x[i]);x[i]=nx;y[i]=ny;w.setBotId(ny,nx,static_cast<int>(i));energy[i]=std::max(0,energy[i]-2);if(flags[i]&1)flags[i]|=4;}advance();break; }
        case 6:{int amount=125*(cmd-47);bool giveEnergy=(next&1)==0;const Dir d=DIRS[facing[i]];int nx=wrapX(x[i]+d.dx,w.getCols()),ny=y[i]+d.dy;
            if(validY(ny,w.getRows())){int id=w.getBotId(ny,nx);if(id>=0&&static_cast<size_t>(id)<size()&&alive[id]){if(giveEnergy){int v=std::min(amount,energy[i]);energy[i]-=v;addEnergy(id,v);}else{int v=std::min(amount,minerals[i]);minerals[i]-=v;addMinerals(id,v);}}}advance();break;}
        case 7:{if(energy[i]<REPRODUCE_COST){dieAtCell(i,w);return;}energy[i]-=REPRODUCE_COST;int nx,ny;if(!findFree(i,w,nx,ny)){dieAtCell(i,w);return;}
            int ce=energy[i]/2;energy[i]-=ce;int cm=minerals[i]/2;minerals[i]-=cm;
            auto childGenome=genome[i]; auto childDiet=diet[i];
            int child=addBot(nx,ny,ce,cm,&childGenome,&childDiet,(facing[i]+4)&7);
            std::uniform_int_distribution<int> coin(0,1);if(coin(rng)){std::uniform_int_distribution<int> gi(0,63),gv(0,63);genome[child][gi(rng)]=static_cast<uint8_t>(gv(rng));}
            w.setBotId(ny,nx,child);advance();flags[i]|=4;break;}
        }
        if(energy[i]<0)energy[i]=0;
    }

    void takeTurn(size_t i, World& w, std::mt19937& rng) {
        flags[i]=static_cast<uint8_t>((flags[i]&1)); pc[i]=0;
        int steps=0; while(alive[i] && !(flags[i]&4) && steps<MAX_STEPS_PER_TURN){execute(i,w,rng);++steps;}
        flags[i]|=4;
    }

    // Auto reproduction matching Bot::reproduce; appends a slot, so references are indices only.
    bool reproduce(size_t i, World& w, std::mt19937& rng) {
        if(!alive[i]||energy[i]<REPRODUCE_THRESHOLD)return false;
        int nx,ny;if(!findFree(i,w,nx,ny)){dieAtCell(i,w);return false;}
        int remain=energy[i]-REPRODUCE_COST, halfE=remain/2, halfM=minerals[i]/2;
        energy[i]=halfE;minerals[i]=halfM;
        auto childGenome=genome[i]; auto childDiet=diet[i];
        int child=addBot(nx,ny,halfE,halfM,&childGenome,&childDiet,0);
        // Original auto-reproduction copies genome/diet; child facing defaults to 0.
        std::uniform_int_distribution<int> coin(0,1);if(coin(rng)){std::uniform_int_distribution<int> gi(0,63),gv(0,63);genome[child][gi(rng)]=static_cast<uint8_t>(gv(rng));}
        w.setBotId(ny,nx,child);return true;
    }

    void compact(World& w) {
        // Most turns have no deaths. Avoid allocating a remap array and scanning
        // every world cell in that common case.
        if (std::find(alive.begin(), alive.end(), uint8_t{0}) == alive.end()) return;

        size_t dst = 0;
        const size_t oldSize = size();
        // Update IDs only at living bots' cells. Dead bots are expected to have
        // cleared their cells at the point of death (attack/dieAtCell/main loop).
        for (size_t src = 0; src < oldSize; ++src) {
            if (!alive[src]) continue;
            if (dst != src) w.setBotId(y[src], x[src], static_cast<int>(dst));
            ++dst;
        }
        auto compactVec = [&](auto& v) {
            size_t out = 0;
            for (size_t in = 0; in < v.size(); ++in) {
                if (alive[in]) {
                    if (out != in) v[out] = std::move(v[in]);
                    ++out;
                }
            }
            v.resize(out);
        };
        compactVec(x); compactVec(y); compactVec(energy); compactVec(minerals);
        compactVec(genome); compactVec(diet); compactVec(facing); compactVec(pc);
        compactVec(flags); compactVec(alive);
    }
    void shuffleOrder(std::mt19937& rng) { order.resize(size()); for(size_t i=0;i<size();++i)order[i]=i;std::shuffle(order.begin(),order.end(),rng); }
};

inline constexpr BotSoA::Dir BotSoA::DIRS[8];
inline constexpr int BotSoA::PHOTO_BASE[13];
