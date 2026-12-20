#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include "Bot.h"

// √руппа = боты с полностью совпадающим геномом (intellect[64]).
// ЂЋюбое различие в гене Ч нова€ группаї.
struct GeneticGroup {
    std::uint64_t hash;          // FNV-1a хэш генома (дл€ быстрой группировки)
    std::array<int, 64> genome;  // эталонный геном группы
    int population;              // число живых особей в группе
};

class GeneticsAnalyzer {
public:
    // FNV-1a по 64 €чейкам генома
    static std::uint64_t genomeHash(const std::array<int, 64>& g) {
        std::uint64_t h = 1469598103934665603ULL;
        for (int v : g) {
            h ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(v));
            h *= 1099511628211ULL;
        }
        return h;
    }

    // ¬озвращает группы, отсортированные по убыванию населени€.
    // „исло генетических групп = результат.size().
    static std::vector<GeneticGroup> analyze(const std::vector<Bot>& bots) {
        // хэш -> индексы групп с этим хэшем (коллизии редки, но возможны)
        std::unordered_map<std::uint64_t, std::vector<std::size_t>> byHash;
        std::vector<GeneticGroup> groups;
        groups.reserve(256);

        for (const Bot& b : bots) {
            if (!b.isAlive()) continue;
            const std::array<int, 64>& g = b.getIntellect();
            const std::uint64_t h = genomeHash(g);

            std::vector<std::size_t>& bucket = byHash[h];
            bool merged = false;
            for (std::size_t gi : bucket) {
                if (groups[gi].genome == g) {   // защита от коллизий хэша
                    ++groups[gi].population;
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                bucket.push_back(groups.size());
                groups.push_back(GeneticGroup{ h, g, 1 });
            }
        }

        std::sort(groups.begin(), groups.end(),
            [](const GeneticGroup& a, const GeneticGroup& b) {
                return a.population > b.population;
            });
        return groups;
    }
};
