#pragma once

#include <array>
#include <stdexcept>
#include <algorithm>
#include <vector>
#include <random>
#include <iostream>
#include "World.h"

class World;

struct Position {
    int x;
    int y;
    Position(int x_val = 0, int y_val = 0) : x(x_val), y(y_val) {}
};

class Bot {
private:
    Position pos;
    int energy;
    int minerals;
    std::array<int, 64> intellect;
    int facingDir;
    bool alive;
    bool actionStopsTurn;
    bool photoUsedThisTurn;
    int scansUsedThisTurn;
    bool turnEnded;
    bool verbose = false;
    std::array<int, 3> diet;

    static constexpr int MAX_MINERALS = 1000;
    static constexpr int MINERAL_TO_ENERGY_RATIO = 2;
    static constexpr int CONVERT_BASE = 125;
    static constexpr int CONVERT_STEP = 125;
    static constexpr int MOVE_COST = 2;
    static constexpr int ATTACK_EMPTY_COST = 10;
    static constexpr int ATK_ENERGY_GAIN = 100;
    static constexpr int MINERAL_SHIELD = 500;
    static constexpr int REPRODUCE_THRESHOLD = 1000;
    static constexpr int REPRODUCE_COST = 200;

    static constexpr int PHOTO_BASE[13] = {
        20, 18, 16, 14, 12, 8, 4, 1,
        0,  0,  0,  0,  0
    };

    // --- Продвижение pc с завершением хода при переполнении ---
    void advancePC(int steps = 1) {
        pc += steps;
        
    }

    int getConvertAmount(int intellectValue) const {
        return CONVERT_BASE + CONVERT_STEP * intellectValue;
    }

    struct DirectionVector { int dx; int dy; };
    static const DirectionVector DIRECTIONS[8];

    // Оптимизированный wrapX: без двойного modulo, через условные ветви
    static int wrapX(int x, int cols) {
        if (x < 0) return x + cols;
        if (x >= cols) return x - cols;
        return x;
    }

    static bool validY(int y, int rows) {
        return y >= 0 && y < rows;
    }

    int pc;
    static constexpr int MAX_STEPS_PER_TURN = 256;

    // Быстрый lookup бота по ID через плоский массив
    static size_t lookupIdx(const std::vector<size_t>& botIndex, int botId) {
        return (botId >= 0 && botId < (int)botIndex.size()) ? botIndex[botId] : static_cast<size_t>(-1);
    }

    bool findFreeCell(const World& world, Position& out) const {
        const int rows = world.getRows();
        const int cols = world.getCols();
        for (int dir = 0; dir < 8; ++dir) {
            const auto& d = DIRECTIONS[dir];
            int nx = wrapX(pos.x + d.dx, cols);
            int ny = pos.y + d.dy;
            if (validY(ny, rows) &&
                world.getBotId(ny, nx) == -1 &&
                !world.hasBiomass(ny, nx)) {
                out = { nx, ny };
                return true;
            }
        }
        return false;
    }

    // --- Настраиваемый порог родства (Этап 1) ---
    // Локальная статическая переменная: едина для всех ботов,
    // не требует определения в .cpp
    static int& relativeThresholdRef() {
        static int threshold = 2;   // стартовый порог — 2, как раньше
        return threshold;
    }

public:
    enum ScanResult {
        SCAN_EMPTY = 1,
        SCAN_BIOMASS = 2,
        SCAN_BOT_ALIEN = 3,
        SCAN_BOT_KIN = 4
    };

    enum AttackResult {
        ATK_EMPTY = 0,
        ATK_BIOMASS = 1,
        ATK_KILL = 2,
        ATK_SHIELDED = 3,
        ATK_BLOCKED = 4,
        ATK_KIN_BLOCKED = 5
    };

    enum ReproduceResult {
        REP_SUCCESS = 0,
        REP_NO_ENERGY = 1,
        REP_DIED = 2
    };

    enum DietType {
        DIET_PHOTO = 0,
        DIET_MINERAL = 1,
        DIET_PREDATION = 2
    };

    int id;

    Bot(int startX, int startY, int startEnergy, int startMinerals, int botId = -1)
        : pos(startX, startY), energy(startEnergy), minerals(startMinerals),
        intellect{}, facingDir(0), alive(true),
        actionStopsTurn(true), turnEnded(false), photoUsedThisTurn(false), scansUsedThisTurn(0), id(botId), pc(0),
        diet{ 33, 33, 34 }
    {
        if (energy < 0) energy = 0;
        if (minerals < 0) minerals = 0;
        if (minerals > MAX_MINERALS) minerals = MAX_MINERALS;
    }

    Bot() : Bot(0, 0, 100, 50) {}

    // --- Геттеры ---
    bool getVerbose() const { return verbose; }
    const Position& getPosition() const { return pos; }
    int getEnergy() const { return energy; }
    int getMinerals() const { return minerals; }
    int getFacingDir() const { return facingDir; }
    bool isAlive() const { return alive; }
    bool getActionStopsTurn() const { return actionStopsTurn; }
    bool isTurnEnded() const { return turnEnded; }
    int getDiet(DietType type) const { return diet[type]; }
    const std::array<int, 3>& getDiet() const { return diet; }
    int getIntellectCell(size_t index) const {
        if (index >= 64) throw std::out_of_range("Индекс интеллекта вне диапазона [0, 63]");
        return intellect[index];
    }
    const std::array<int, 64>& getIntellect() const { return intellect; }
    int getPC() const { return pc; }
    void resetPC() { pc = 0; }
    static int getReproduceThreshold() { return REPRODUCE_THRESHOLD; }

    // --- Настраиваемый порог родства (Этап 1) ---
    static int getRelativeThreshold() { return relativeThresholdRef(); }
    static void setRelativeThreshold(int value) {
        // осмысленный диапазон: 1 — только точные клоны, 64 — все боты родственники
        if (value >= 1 && value <= 64)
            relativeThresholdRef() = value;
    }

    // --- Сеттеры ---
    void setVerbose(bool v) { verbose = v; }
    void setPosition(int x, int y) { pos.x = x; pos.y = y; }

    void changeEnergy(int delta) {
        energy += delta;
        if (energy < 0) energy = 0;
    }

    void addEnergy(int amount) {
        energy += amount;
        if (energy > 999) energy = 999;
        if (energy < 0) energy = 0;
    }

    void addMinerals(int amount) {
        minerals = std::min(minerals + amount, MAX_MINERALS);
        if (minerals < 0) minerals = 0;
    }

    void setIntellectCell(size_t index, int value) {
        if (index >= 64) throw std::out_of_range("Индекс интеллекта вне диапазона [0, 63]");
        intellect[index] = value;
    }

    void fillIntellect(int value) { intellect.fill(value); }
    void setActionStopsTurn(bool value) { actionStopsTurn = value; }

    void setDiet(int photo, int mineral, int predation) {
        int sum = photo + mineral + predation;
        if (sum != 100) throw std::invalid_argument("Сумма диет должна быть 100");
        diet = { photo, mineral, predation };
    }

    void kill() {
        alive = false;
        energy = 0;
        minerals = 0;
    }

    void startTurn() { turnEnded = false; photoUsedThisTurn = false; scansUsedThisTurn = 0; }

    // --- Проверка родства ---
    // Порог различий настраивается глобально: relativeThresholdRef().
    // Влияет и на scan (SCAN_BOT_KIN), и на attack (ATK_KIN_BLOCKED) —
    // правки в них не нужны.
    bool isRelative(const Bot& other) const {
        const int maxDiff = relativeThresholdRef();
        int diffCount = 0;
        for (size_t i = 0; i < 64; ++i) {
            if (intellect[i] != other.intellect[i]) {
                if (++diffCount > maxDiff) return false;
            }
        }
        return true;
    }

    // --- Сдвиг диеты (integer-only, без float) ---
    void applyDiet(DietType source, int energyGained);

    // --- Фотосинтез ---
    int photosynthesis(int segment) {
        if (segment < 0 || segment > 12)
            throw std::out_of_range("Сегмент должен быть в диапазоне [0, 12]");
        int base = PHOTO_BASE[segment];
        if (base == 0) return 0;
        int gained = base + (base * minerals) / 1000;
        energy += gained;
        if (gained > 0)
            applyDiet(DIET_PHOTO, gained);
        return gained;
    }

    // --- Сканер ---
    int scan(World& world, const std::vector<Bot>& allBots,
        const std::vector<size_t>& botIndex,
        int scanDepth = 1) const;

    // --- Атака ---
    struct AttackOutcome {
        AttackResult result;
        int energyDelta;
    };

    AttackOutcome attack(World& world, std::vector<Bot>& allBots,
        const std::vector<size_t>& botIndex);

    // --- Размножение ---
    ReproduceResult reproduce(World& world, int childId, Bot& newBot, std::mt19937& rng);

    // --- Выполнение одной инструкции ---
    void executeStep(World& world, std::vector<Bot>& allBots,
        std::vector<Bot>& newBots, int& newBotId,
        std::mt19937& rng,
        const std::vector<size_t>& botIndex);

    // --- Полный ход ---
    void takeTurn(World& world, std::vector<Bot>& allBots,
        std::vector<Bot>& newBots, int& newBotId,
        std::mt19937& rng,
        const std::vector<size_t>& botIndex);
};

// --- Направления ---
const Bot::DirectionVector Bot::DIRECTIONS[8] = {
    { 0, -1}, // 0: UP
    { 1,  0}, // 1: RIGHT
    { 1,  1}, // 2: DOWN_RIGHT
    { 0,  1}, // 3: DOWN
    {-1,  1}, // 4: DOWN_LEFT
    {-1,  0}, // 5: LEFT
    {-1, -1}, // 6: UP_LEFT
    { 1, -1}  // 7: UP_RIGHT
};

// --- applyDiet (integer-only) ---
inline void Bot::applyDiet(DietType source, int energyGained) {
    int shift = (energyGained < 10) ? 1 : energyGained / 10;
    int targetVal = diet[source];
    shift = std::min(shift, 100 - targetVal);
    if (shift <= 0) return;

    int otherIdx[2];
    int otherCount = 0;
    for (int i = 0; i < 3; ++i) {
        if (i != (int)source)
            otherIdx[otherCount++] = i;
    }

    if (diet[otherIdx[0]] < diet[otherIdx[1]])
        std::swap(otherIdx[0], otherIdx[1]);

    int remaining = shift;
    int d0 = diet[otherIdx[0]];
    int dTarget = diet[source];
    int loss0 = 0;

    int denom = d0 + dTarget;
    if (denom > 0) {
        // Integer rounding to nearest: (shift * d0 + denom/2) / denom
        loss0 = (shift * d0 + denom / 2) / denom;
    }
    int actualLoss0 = loss0;
    if (actualLoss0 > d0) actualLoss0 = d0;
    if (actualLoss0 > remaining) actualLoss0 = remaining;
    loss0 = actualLoss0;

    diet[otherIdx[0]] -= loss0;
    remaining -= loss0;

    int loss1 = remaining;
    if (loss1 > diet[otherIdx[1]]) loss1 = diet[otherIdx[1]];
    diet[otherIdx[1]] -= loss1;
    remaining -= loss1;

    if (remaining > 0) {
        int extra = remaining;
        if (extra > diet[otherIdx[0]]) extra = diet[otherIdx[0]];
        diet[otherIdx[0]] -= extra;
        remaining -= extra;
    }

    diet[(int)source] += (shift - remaining);

    int sum = diet[0] + diet[1] + diet[2];
    if (sum != 100) {
        diet[(int)source] += (100 - sum);
        diet[(int)source] = std::clamp(diet[(int)source], 0, 100);
    }
}

// --- scan ---
inline int Bot::scan(World& world, const std::vector<Bot>& allBots,
    const std::vector<size_t>& botIndex,
    int scanDepth) const {
    const int rows = world.getRows();
    const int cols = world.getCols();
    const auto& d = DIRECTIONS[facingDir];

    for (int step = 1; step <= scanDepth; ++step) {
        int nx = wrapX(pos.x + d.dx * step, cols);
        int ny = pos.y + d.dy * step;

        if (!validY(ny, rows)) return SCAN_EMPTY;

        int botId = world.getBotId(ny, nx);

        if (botId != -1) {
            if (botId == this->id) return SCAN_BOT_KIN;

            size_t idx = lookupIdx(botIndex, botId);
            if (idx < allBots.size()) {
                const Bot& other = allBots[idx];
                if (other.isAlive())
                    return isRelative(other) ? SCAN_BOT_KIN : SCAN_BOT_ALIEN;
            }
            return SCAN_BOT_ALIEN;
        }

        if (world.hasBiomass(ny, nx)) return SCAN_BIOMASS;
    }
    return SCAN_EMPTY;
}

// --- attack ---
inline Bot::AttackOutcome Bot::attack(World& world, std::vector<Bot>& allBots,
    const std::vector<size_t>& botIndex) {
    const int rows = world.getRows();
    const int cols = world.getCols();
    const auto& d = DIRECTIONS[facingDir];

    int nx = wrapX(pos.x + d.dx, cols);
    int ny = pos.y + d.dy;

    if (!validY(ny, rows)) {
        energy -= ATTACK_EMPTY_COST;
        if (energy < 0) energy = 0;
        if (actionStopsTurn) turnEnded = true;
        return { ATK_BLOCKED, -ATTACK_EMPTY_COST };
    }

    int targetBotId = world.getBotId(ny, nx);

    // Пустая ячейка
    if (targetBotId == -1 && !world.hasBiomass(ny, nx)) {
        energy -= ATTACK_EMPTY_COST;
        if (energy < 0) energy = 0;
        if (actionStopsTurn) turnEnded = true;
        return { ATK_EMPTY, -ATTACK_EMPTY_COST };
    }

    // Биомасса
    if (targetBotId == -1 && world.hasBiomass(ny, nx)) {
        world.removeBiomass(ny, nx);
        energy += ATK_ENERGY_GAIN;
        applyDiet(DIET_PREDATION, ATK_ENERGY_GAIN);
        if (actionStopsTurn) turnEnded = true;
        return { ATK_BIOMASS, ATK_ENERGY_GAIN };
    }

    // Поиск жертвы через плоский массив
    Bot* victim = nullptr;
    size_t idx = lookupIdx(botIndex, targetBotId);
    if (idx < allBots.size()) {
        Bot& bot = allBots[idx];
        if (bot.id != this->id && bot.isAlive())
            victim = &bot;
    }

    if (!victim) {
        energy -= ATTACK_EMPTY_COST;
        if (energy < 0) energy = 0;
        if (actionStopsTurn) turnEnded = true;
        return { ATK_EMPTY, -ATTACK_EMPTY_COST };
    }

    // Щит минералов
    if (victim->getMinerals() >= MINERAL_SHIELD) {
        victim->addMinerals(-victim->getMinerals());
        energy -= ATTACK_EMPTY_COST;
        if (energy < 0) energy = 0;
        if (actionStopsTurn) turnEnded = true;
        return { ATK_SHIELDED, -ATTACK_EMPTY_COST };
    }

    // Убийство
    int victimEnergy = victim->getEnergy();
    int gained = ATK_ENERGY_GAIN + victimEnergy / 2;
    victim->kill();
    world.clearCell(ny, nx);
    energy += gained;
    applyDiet(DIET_PREDATION, gained);
    if (actionStopsTurn) turnEnded = true;
    return { ATK_KILL, gained };
}

//// --- executeStep (switch на cmd >> 3, bitwise AND вместо modulo) ---
//inline void Bot::executeStep(World& world, std::vector<Bot>& allBots,std::vector<Bot>& newBots, int& newBotId,std::mt19937& rng,const std::vector<size_t>& botIndex) {
//
//  
//
//    
//       
//
//    int cmd = intellect[pc];
// 
//    switch (cmd >> 3) {
//
//    case 0: { // 0-7: конвертация минералов
//        int needed = getConvertAmount(cmd);
//        int toConvert = std::min(needed, minerals);
//        minerals -= toConvert;
//        int gained = toConvert * MINERAL_TO_ENERGY_RATIO;
//        energy += gained;
//        if (gained > 0)
//            applyDiet(DIET_MINERAL, gained);
//        advancePC(1);
//        break;
//    }
//
//    case 1: { // 8-15: фотосинтез — только 1 раз за ход
//        if (!photoUsedThisTurn) {
//            int seg = world.getSegment(pos.y);
//            photosynthesis(seg);
//            photoUsedThisTurn = true;
//        }
//        advancePC(1);
//        break;
//    }
//
//    case 2: { // 16-23: поворот + сканирование
//
//        const int nextIdx = (pc == 63) ? 1 : (pc + 1);
//        const bool useAbsolute = (intellect[nextIdx] & 1) != 0;
//
//        int seen;
//        if (useAbsolute) {
//            facingDir = (cmd - 16) & 7;
//        }
//        else {
//            facingDir = (facingDir + cmd) & 7;
//        }
//        // Не более 5 инструкций scan за ход каждого бота.
//        // После достижения лимита сканирование считается пустым.
//        if (scansUsedThisTurn < 5) {
//            ++scansUsedThisTurn;
//            seen = scan(world, allBots, botIndex, 1);
//        }
//        else {
//            seen = SCAN_EMPTY;
//        }
//        advancePC(seen);
//        break;
//    }
//
//    case 3: { // 24-31: атака
//        attack(world, allBots, botIndex);
//        if (!turnEnded) advancePC(1);
//        break;
//    }
//
//    case 4: { // 32-39: безусловный переход
//        int steps = cmd - 31;
//        advancePC(steps);
//        break;
//
//    }
//
//    case 5: { // 40-47: перемещение
//        const int nextIdx = (pc == 63) ? 1 : (pc + 1);
//        const bool useAbsolute = (intellect[nextIdx] & 1) != 0;
//
//        int offset = cmd - 40;
//        int dirIndex = useAbsolute ? offset : (facingDir + offset) & 7;
//        const auto& d = DIRECTIONS[dirIndex];
//        int rows = world.getRows();
//        int cols = world.getCols();
//        int nx = wrapX(pos.x + d.dx, cols);
//        int ny = pos.y + d.dy;
//
//        if (validY(ny, rows) &&
//            world.getBotId(ny, nx) == -1 &&
//            !world.hasBiomass(ny, nx)) {
//            world.clearCell(pos.y, pos.x);
//            pos.x = nx;
//            pos.y = ny;
//            world.setBotId(pos.y, pos.x, id);
//            energy -= MOVE_COST;
//            if (energy < 0) energy = 0;
//            if (actionStopsTurn) turnEnded = true;
//        }
//        advancePC(1);
//        break;
//    }
//
//    case 6: { // 48-55: передача ресурсов (unified, без getFrontCell)
//        const int nextIdx = (pc == 63) ? 1 : (pc + 1);
//        const int nextVal = intellect[nextIdx];
//        const bool transferEnergy = (nextVal & 1) == 0;
//
//        int amount = 125 * (cmd - 47);
// 
//
//        const auto& d = DIRECTIONS[facingDir];
//        const int rows = world.getRows();
//        const int cols = world.getCols();
//        int frontX = wrapX(pos.x + d.dx, cols);
//        int frontY = pos.y + d.dy;
//
//        if (validY(frontY, rows)) {
//            int targetId = world.getBotId(frontY, frontX);
//            if (targetId != -1) {
//                size_t idx = lookupIdx(botIndex, targetId);
//                if (idx < allBots.size()) {
//                    Bot& other = allBots[idx];
//                    if (other.isAlive()) {
//                        if (transferEnergy) {
//                            int actual = std::min(amount, energy);
//                            energy -= actual;
//                            other.addEnergy(actual);
//                        }
//                        else {
//                            int actual = std::min(amount, minerals);
//                            minerals -= actual;
//                            other.addMinerals(actual);
//                        }
//                    }
//                }
//            }
//        }
//        advancePC(1);
//        break;
//    }
//
//    case 7: { // 56-63: создание потомка
//        if (cmd >= 60) {
//            int resourceJump = 0;
//
//            switch (cmd) {
//            case 60: resourceJump = energy / 200; break;
//            case 61: resourceJump = energy / 500; break;
//            case 62: resourceJump = minerals / 200; break;
//            case 63: resourceJump = minerals / 500; break;
//            }
//
//            // Обычный шаг + дополнительный переход по ресурсам
//            advancePC(resourceJump);
//            break;
//        }
//        else {
//            if (energy < REPRODUCE_COST) {
//                world.setBiomass(pos.y, pos.x, true);
//                world.clearCell(pos.y, pos.x);
//                kill();
//                turnEnded = true;
//                return;
//            }
//            energy -= REPRODUCE_COST;
//
//            Position childPos;
//            if (!findFreeCell(world, childPos)) {
//                world.setBiomass(pos.y, pos.x, true);
//                world.clearCell(pos.y, pos.x);
//                kill();
//                turnEnded = true;
//                return;
//            }
//
//            int childEnergy = energy / 2;
//            energy -= childEnergy;
//            int childMinerals = minerals / 2;
//            minerals -= childMinerals;
//
//            Bot child(childPos.x, childPos.y, childEnergy, childMinerals, newBotId++);
//            child.intellect = intellect;
//            child.diet = diet;
//            child.facingDir = (facingDir + 4) & 7;
//
//            // Мутация: 50%
//            std::uniform_int_distribution<int> chanceDist(0, 1);
//            if (chanceDist(rng) == 1) {
//                std::uniform_int_distribution<int> cellIdxDist(0, 63);
//                std::uniform_int_distribution<int> valueDist(0, 63);
//                child.setIntellectCell(cellIdxDist(rng), valueDist(rng));
//            }
//
//            world.setBotId(childPos.y, childPos.x, child.id);
//            newBots.push_back(std::move(child));
//            advancePC(1);
//            turnEnded = true;
//            break;
//        }
//      }
//    } // switch
//
//}

// --- takeTurn ---
inline void Bot::takeTurn(World& world, std::vector<Bot>& allBots,
    std::vector<Bot>& newBots, int& newBotId,
    std::mt19937& rng,
    const std::vector<size_t>& botIndex) {
    startTurn();
    pc = 0;
    int steps = 0;

    //if (verbose) {
    //    std::cout << "Ход бота #" << id
    //        << " | E=" << energy
    //        << " | M=" << minerals
    //        << " | dir=" << facingDir
    //        << " | pc=" << pc
    //        << " | diet=[" << diet[0] << "/" << diet[1] << "/" << diet[2] << "]"
    //        << " | pos=(" << pos.x << "," << pos.y << ")"
    //        << std::endl;
    //}

    while (!turnEnded && pc < 64) {


        if (pc < 0 || pc >= 64) pc = 0;

        int cmd = intellect[pc];

        switch (cmd >> 3) {

        case 0: { // 0-7: конвертация минералов
            int needed = getConvertAmount(cmd);
            int toConvert = std::min(needed, minerals);
            minerals -= toConvert;
            int gained = toConvert * MINERAL_TO_ENERGY_RATIO;
            energy += gained;
            if (gained > 0)
                applyDiet(DIET_MINERAL, gained);
            advancePC(1);
            break;
        }

        case 1: { // 8-15: фотосинтез — только 1 раз за ход
            if (!photoUsedThisTurn) {
                int seg = world.getSegment(pos.y);
                photosynthesis(seg);
                photoUsedThisTurn = true;
            }
            advancePC(1);
            break;
        }

        case 2: { // 16-23: поворот + сканирование

            const int nextIdx = (pc == 63) ? 1 : (pc + 1);
            const bool useAbsolute = (intellect[nextIdx] & 1) != 0;

            int seen;
            if (useAbsolute) {
                facingDir = (cmd - 16) & 7;
            }
            else {
                facingDir = (facingDir + cmd) & 7;
            }
            // Не более 5 инструкций scan за ход каждого бота.
            // После достижения лимита сканирование считается пустым.
            if (scansUsedThisTurn < 5) {
                ++scansUsedThisTurn;
                seen = scan(world, allBots, botIndex, 1);
            }
            else {
                seen = SCAN_EMPTY;
            }
            advancePC(seen);
            break;
        }

        case 3: { // 24-31: атака
            attack(world, allBots, botIndex);
            if (!turnEnded) advancePC(1);
            break;
        }

        case 4: { // 32-39: безусловный переход
            int steps = cmd - 31;
            advancePC(steps);
            break;

        }

        case 5: { // 40-47: перемещение
            const int nextIdx = (pc == 63) ? 1 : (pc + 1);
            const bool useAbsolute = (intellect[nextIdx] & 1) != 0;

            int offset = cmd - 40;
            int dirIndex = useAbsolute ? offset : (facingDir + offset) & 7;
            const auto& d = DIRECTIONS[dirIndex];
            int rows = world.getRows();
            int cols = world.getCols();
            int nx = wrapX(pos.x + d.dx, cols);
            int ny = pos.y + d.dy;

            if (validY(ny, rows) &&
                world.getBotId(ny, nx) == -1 &&
                !world.hasBiomass(ny, nx)) {
                world.clearCell(pos.y, pos.x);
                pos.x = nx;
                pos.y = ny;
                world.setBotId(pos.y, pos.x, id);
                energy -= MOVE_COST;
                if (energy < 0) energy = 0;
                if (actionStopsTurn) turnEnded = true;
            }
            advancePC(1);
            break;
        }

        case 6: { // 48-55: передача ресурсов (unified, без getFrontCell)
            const int nextIdx = (pc == 63) ? 1 : (pc + 1);
            const int nextVal = intellect[nextIdx];
            const bool transferEnergy = (nextVal & 1) == 0;

            int amount = 125 * (cmd - 47);


            const auto& d = DIRECTIONS[facingDir];
            const int rows = world.getRows();
            const int cols = world.getCols();
            int frontX = wrapX(pos.x + d.dx, cols);
            int frontY = pos.y + d.dy;

            if (validY(frontY, rows)) {
                int targetId = world.getBotId(frontY, frontX);
                if (targetId != -1) {
                    size_t idx = lookupIdx(botIndex, targetId);
                    if (idx < allBots.size()) {
                        Bot& other = allBots[idx];
                        if (other.isAlive()) {
                            if (transferEnergy) {
                                int actual = std::min(amount, energy);
                                energy -= actual;
                                other.addEnergy(actual);
                            }
                            else {
                                int actual = std::min(amount, minerals);
                                minerals -= actual;
                                other.addMinerals(actual);
                            }
                        }
                    }
                }
            }
            advancePC(1);
            break;
        }

        case 7: { // 56-63: создание потомка
            if (cmd >= 60) {
                int resourceJump = 0;

                switch (cmd) {
                case 60: resourceJump = energy / 200; break;
                case 61: resourceJump = energy / 500; break;
                case 62: resourceJump = minerals / 200; break;
                case 63: resourceJump = minerals / 500; break;
                }

                // Обычный шаг + дополнительный переход по ресурсам
                advancePC(resourceJump);
                break;
            }
            else {
                if (energy < REPRODUCE_COST) {
                    world.setBiomass(pos.y, pos.x, true);
                    world.clearCell(pos.y, pos.x);
                    kill();
                    turnEnded = true;
                    return;
                }
                energy -= REPRODUCE_COST;

                Position childPos;
                if (!findFreeCell(world, childPos)) {
                    world.setBiomass(pos.y, pos.x, true);
                    world.clearCell(pos.y, pos.x);
                    kill();
                    turnEnded = true;
                    return;
                }

                int childEnergy = energy / 2;
                energy -= childEnergy;
                int childMinerals = minerals / 2;
                minerals -= childMinerals;

                Bot child(childPos.x, childPos.y, childEnergy, childMinerals, newBotId++);
                child.intellect = intellect;
                child.diet = diet;
                child.facingDir = (facingDir + 4) & 7;

                // Мутация: 50%
                std::uniform_int_distribution<int> chanceDist(0, 1);
                if (chanceDist(rng) == 1) {
                    std::uniform_int_distribution<int> cellIdxDist(0, 63);
                    std::uniform_int_distribution<int> valueDist(0, 63);
                    child.setIntellectCell(cellIdxDist(rng), valueDist(rng));
                }

                world.setBotId(childPos.y, childPos.x, child.id);
                newBots.push_back(std::move(child));
                advancePC(1);
                turnEnded = true;
                break;
            }
        }
        } // switch
        ++pc;

        if (pc >= 64)
        {
            pc = 0;
            turnEnded = true;
        }
    }

    turnEnded = true;

    //if (verbose) {
    //    std::cout << "Конец хода #" << id
    //        << " | шагов: " << steps
    //        << " | E=" << energy
    //        << " | M=" << minerals
    //        << " | pc=" << pc
    //        << std::endl;
    //}
    changeEnergy(-1);
}

// --- reproduce ---
inline Bot::ReproduceResult Bot::reproduce(World& world, int childId, Bot& newBot, std::mt19937& rng) {
    if (energy < REPRODUCE_THRESHOLD)
        return REP_NO_ENERGY;

    Position childPos;
    if (!findFreeCell(world, childPos)) {
        world.setBiomass(pos.y, pos.x, true);
        world.clearCell(pos.y, pos.x);
        kill();
        return REP_DIED;
    }

    int remaining = energy - REPRODUCE_COST;
    int halfEnergy = remaining / 2;
    int halfMinerals = minerals / 2;

    newBot = Bot(childPos.x, childPos.y, halfEnergy, halfMinerals, childId);
    newBot.intellect = intellect;
    newBot.diet = diet;

    std::uniform_int_distribution<int> chanceDist(0, 1);
    if (chanceDist(rng) == 1) {
        std::uniform_int_distribution<int> cellIdxDist(0, 63);
        std::uniform_int_distribution<int> valueDist(0, 63);
        newBot.setIntellectCell(cellIdxDist(rng), valueDist(rng));
    }

    energy = halfEnergy;
    minerals = halfMinerals;

    world.setBotId(childPos.y, childPos.x, childId);

    if (actionStopsTurn) turnEnded = true;
    return REP_SUCCESS;
}
