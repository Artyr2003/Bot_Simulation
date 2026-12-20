#pragma once

#include "Bot.h"
#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

// Canonical population storage: each persistent field occupies its own
// contiguous column. Bot objects are temporary compatibility adapters only.
class BotSoA {
private:
    std::vector<int> id_, x_, y_, energy_, minerals_, facingDir_, pc_;
    std::vector<unsigned char> alive_, actionStopsTurn_, verbose_;
    std::array<std::vector<int>, 3> diet_;
    std::array<std::vector<int>, 64> intellect_;

public:
    void reserve(std::size_t n) {
        id_.reserve(n); x_.reserve(n); y_.reserve(n);
        energy_.reserve(n); minerals_.reserve(n);
        facingDir_.reserve(n); pc_.reserve(n);
        alive_.reserve(n); actionStopsTurn_.reserve(n); verbose_.reserve(n);
        for (auto& col : diet_) col.reserve(n);
        for (auto& col : intellect_) col.reserve(n);
    }

    std::size_t size() const noexcept { return id_.size(); }
    bool empty() const noexcept { return id_.empty(); }

    void clear() {
        id_.clear(); x_.clear(); y_.clear(); energy_.clear(); minerals_.clear();
        facingDir_.clear(); pc_.clear(); alive_.clear();
        actionStopsTurn_.clear(); verbose_.clear();
        for (auto& col : diet_) col.clear();
        for (auto& col : intellect_) col.clear();
    }

    void push_back(const Bot& bot) {
        append(bot.exportPersistentState());
    }

    void append(const BotPersistentState& s) {
        id_.push_back(s.id); x_.push_back(s.x); y_.push_back(s.y);
        energy_.push_back(s.energy); minerals_.push_back(s.minerals);
        facingDir_.push_back(s.facingDir); pc_.push_back(s.pc);
        alive_.push_back(static_cast<unsigned char>(s.alive));
        actionStopsTurn_.push_back(static_cast<unsigned char>(s.actionStopsTurn));
        verbose_.push_back(static_cast<unsigned char>(s.verbose));
        for (std::size_t d = 0; d < 3; ++d) diet_[d].push_back(s.diet[d]);
        for (std::size_t g = 0; g < 64; ++g) intellect_[g].push_back(s.intellect[g]);
    }

    void assign(const std::vector<Bot>& bots) {
        clear();
        reserve(bots.size());
        for (const Bot& b : bots) push_back(b);
    }

    std::vector<Bot> materialize() const {
        std::vector<Bot> result;
        result.reserve(size());
        for (std::size_t i = 0; i < size(); ++i) {
            BotPersistentState s;
            s.id = id_[i]; s.x = x_[i]; s.y = y_[i];
            s.energy = energy_[i]; s.minerals = minerals_[i];
            s.facingDir = facingDir_[i]; s.pc = pc_[i];
            s.alive = alive_[i] != 0;
            s.actionStopsTurn = actionStopsTurn_[i] != 0;
            s.verbose = verbose_[i] != 0;
            for (std::size_t d = 0; d < 3; ++d) s.diet[d] = diet_[d][i];
            for (std::size_t g = 0; g < 64; ++g) s.intellect[g] = intellect_[g][i];
            Bot b;
            b.importPersistentState(s);
            result.push_back(std::move(b));
        }
        return result;
    }

    int idAt(std::size_t i) const { return id_.at(i); }
    int xAt(std::size_t i) const { return x_.at(i); }
    int yAt(std::size_t i) const { return y_.at(i); }
    int energyAt(std::size_t i) const { return energy_.at(i); }
    int mineralsAt(std::size_t i) const { return minerals_.at(i); }
    int dietAt(std::size_t i, std::size_t d) const { return diet_.at(d).at(i); }
    int intellectAt(std::size_t i, std::size_t g) const { return intellect_.at(g).at(i); }
    bool aliveAt(std::size_t i) const { return alive_.at(i) != 0; }
};
