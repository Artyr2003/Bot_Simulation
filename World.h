#pragma once

#include <vector>
#include <stdexcept>

class World {
private:
    int rows;
    int cols;
    std::vector<int> grid;       // ID бота, -1 = пусто
    std::vector<bool> biomass;   // true = биомасса
    int segmentHeight;

    // Быстрый индекс без проверки границ (для внутреннего использования)
    inline size_t idxFast(int row, int col) const {
        return static_cast<size_t>(row) * static_cast<size_t>(cols) + static_cast<size_t>(col);
    }

    // Индекс с проверкой границ (для публичных методов)
    inline size_t idxChecked(int row, int col) const {
        if (row < 0 || row >= rows || col < 0 || col >= cols) {
            throw std::out_of_range("World coordinates out of bounds");
        }
        return idxFast(row, col);
    }

public:
    enum class ZoneType { NONE, TOP, BOTTOM, BOTH };

    World(int y, int x) : rows(y), cols(x) {
        if (rows <= 0 || cols <= 0) {
            throw std::invalid_argument("World dimensions must be positive");
        }
        grid.assign(static_cast<size_t>(rows) * static_cast<size_t>(cols), -1);
        biomass.assign(static_cast<size_t>(rows) * static_cast<size_t>(cols), false);
        segmentHeight = rows / 13;
    }

    // --- Боты ---
    int getBotId(int row, int col) const {
        return grid[idxChecked(row, col)];
    }

    int setBotId(int row, int col, int botId) {
        size_t idx = idxChecked(row, col);
        int oldId = grid[idx];
        grid[idx] = botId;
        return oldId;
    }

    void clearCell(int row, int col) {
        grid[idxChecked(row, col)] = -1;
    }

    bool isCellOccupied(int row, int col) const {
        return getBotId(row, col) != -1;
    }

    // --- Биомасса ---
    bool hasBiomass(int row, int col) const {
        return biomass[idxChecked(row, col)];
    }

    void setBiomass(int row, int col, bool value) {
        biomass[idxChecked(row, col)] = value;
    }

    void addBiomass(int row, int col) { setBiomass(row, col, true); }
    void removeBiomass(int row, int col) { setBiomass(row, col, false); }

    // --- Размеры ---
    int getRows() const { return rows; }
    int getCols() const { return cols; }

    // --- Зоны ---
    int getSegmentHeight() const { return segmentHeight; }

    int getSegment(int row) const {
        if (segmentHeight <= 0) return -1;
        int seg = row / segmentHeight;
        return seg >= 13 ? 12 : seg;
    }

    ZoneType getZoneType(int row) const {
        if (segmentHeight <= 0) return ZoneType::NONE;
        int topEnd = 8 * segmentHeight;
        int bottomStart = 5 * segmentHeight;
        if (row < bottomStart) return ZoneType::TOP;
        if (row >= topEnd) return ZoneType::BOTTOM;
        return ZoneType::BOTH;
    }

    bool isInTopZone(int row) const {
        auto z = getZoneType(row);
        return z == ZoneType::TOP || z == ZoneType::BOTH;
    }

    bool isInBottomZone(int row) const {
        auto z = getZoneType(row);
        return z == ZoneType::BOTTOM || z == ZoneType::BOTH;
    }

    bool isInOverlap(int row) const {
        return getZoneType(row) == ZoneType::BOTH;
    }

    int getTopZoneStart() const { return 0; }
    int getTopZoneEnd() const { return 8 * segmentHeight; }
    int getBottomZoneStart() const { return 5 * segmentHeight; }
    int getBottomZoneEnd() const { return rows; }
    int getOverlapStart() const { return 5 * segmentHeight; }
    int getOverlapEnd() const { return 8 * segmentHeight; }
};
