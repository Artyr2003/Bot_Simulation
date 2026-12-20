#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <cmath>
#include "Text.h"

class Panel {
public:
    // ?? Прокси-объект: ведёт себя как Button&, но не хранит SFML-объекты ??
    // Возвращается из getButton(). Изменения пишутся прямо в Panel.

    class CellRef {
        friend class Panel;
        Panel* panel;
        size_t index;
        CellRef(Panel* p, size_t i) : panel(p), index(i) {}

    public:
        void setText(const std::wstring& str) { panel->setCellText(index, str); }
        void setText(const std::string& str) { panel->setCellText(index, std::wstring(str.begin(), str.end())); }
        void setText(const wchar_t* str) { panel->setCellText(index, str); }

        void setColors(const sf::Color& normal, const sf::Color& pressed) {
            panel->cells[index].normalColor = normal;
            panel->cells[index].pressedColor = pressed;
            panel->layoutDirty = true;                    // ? добавлено
        }

        void setNormalColor(const sf::Color& c) {
            panel->cells[index].normalColor = c;
            panel->layoutDirty = true;                    // ? добавлено
        }

        void setPressedColor(const sf::Color& c) {
            panel->cells[index].pressedColor = c;
            panel->layoutDirty = true;                    // ? добавлено
        }

        bool getIsPressed() const { return panel->cells[index].isPressed; }
        float getWidth() const { return panel->cellWidth; }
        float getHeight() const { return panel->cellHeight; }

        sf::Vector2f getPosition() const {
            size_t r = index / panel->cols;
            size_t c = index % panel->cols;
            return { panel->panelX + c * panel->cellWidth,
                     panel->panelY + r * panel->cellHeight };
        }
    };

private:
    // ?? Компактное состояние одной ячейки (~56 байт) ??
    struct CellData {
        bool isPressed = false;
        bool hasCustomText = false;
        std::wstring text;
        sf::Color normalColor = sf::Color(60, 120, 60);
        sf::Color pressedColor = sf::Color(180, 60, 60);
    };

    std::vector<CellData> cells;
    size_t cols = 0;
    size_t rows = 0;

    float panelX = 0.f;
    float panelY = 0.f;
    float totalWidth = 0.f;
    float totalHeight = 0.f;
    float cellWidth = 0.f;
    float cellHeight = 0.f;

    const sf::Font& fontRef;
    unsigned int fontSize = 20;
    float borderThickness = 1.0f;
    sf::Color borderColor = sf::Color::Black;
    sf::Color defaultNormal = sf::Color(60, 120, 60);
    sf::Color defaultPressed = sf::Color(180, 60, 60);

    // Переиспользуемые объекты рендера (нулевые аллокации в цикле)
    sf::VertexArray quadArray;        // все прямоугольники — один draw-call
    sf::Text renderText;             // для отрисовки текста отдельных ячеек
    bool layoutDirty = true;         // нужно перестроить vertex array

    void updateCellSize() {
        cellWidth = (cols > 0) ? totalWidth / static_cast<float>(cols) : 0.f;
        cellHeight = (rows > 0) ? totalHeight / static_cast<float>(rows) : 0.f;
    }

    // O(1) — математический hit-test, без цикла
    size_t posToIndex(float x, float y) const {
        if (x < panelX || y < panelY) return SIZE_MAX;
        float lx = x - panelX;
        float ly = y - panelY;
        if (lx >= totalWidth || ly >= totalHeight) return SIZE_MAX;
        size_t c = static_cast<size_t>(lx / cellWidth);
        size_t r = static_cast<size_t>(ly / cellHeight);
        if (c >= cols || r >= rows) return SIZE_MAX;
        return r * cols + c;
    }

    void setCellText(size_t idx, const std::wstring& str) {
        if (idx >= cells.size()) return;
        cells[idx].text = str;
        cells[idx].hasCustomText = !str.empty();
    }

    void rebuildQuads() {
        quadArray.clear();
        quadArray.setPrimitiveType(sf::Quads);
        quadArray.resize(cols * rows * 4);

        for (size_t r = 0; r < rows; ++r) {
            for (size_t c = 0; c < cols; ++c) {
                size_t idx = r * cols + c;
                size_t v = idx * 4;

                float x = panelX + c * cellWidth;
                float y = panelY + r * cellHeight;

                const sf::Color& col = cells[idx].isPressed
                    ? cells[idx].pressedColor
                    : cells[idx].normalColor;

                quadArray[v + 0].position = { x, y };
                quadArray[v + 1].position = { x + cellWidth, y };
                quadArray[v + 2].position = { x + cellWidth, y + cellHeight };
                quadArray[v + 3].position = { x, y + cellHeight };

                for (int k = 0; k < 4; ++k)
                    quadArray[v + k].color = col;
            }
        }
        layoutDirty = false;
    }

public:
    Panel(float x, float y, float width, float height,
        size_t gridCols, size_t gridRows,
        const sf::Font& font,
        unsigned int textSz = 20,
        const sf::Color& normalCol = sf::Color(60, 120, 60),
        const sf::Color& pressedCol = sf::Color(180, 60, 60))
        : cols(gridCols), rows(gridRows),
        panelX(x), panelY(y),
        totalWidth(width), totalHeight(height),
        fontRef(font), fontSize(textSz),
        defaultNormal(normalCol), defaultPressed(pressedCol)
    {
        cells.resize(cols * rows);
        for (auto& cell : cells) {
            cell.normalColor = normalCol;
            cell.pressedColor = pressedCol;
        }
        updateCellSize();

        renderText.setFont(fontRef);
        renderText.setCharacterSize(fontSize);
        renderText.setFillColor(sf::Color::White);

        rebuildQuads();
    }

    // ?? События ??
    bool handleEvent(const sf::Event& e, const sf::RenderWindow& window) {
        if (e.type == sf::Event::MouseButtonPressed) {
            sf::Vector2f worldPos = window.mapPixelToCoords(
                sf::Vector2i(e.mouseButton.x, e.mouseButton.y));

            size_t idx = posToIndex(worldPos.x, worldPos.y);
            if (idx != SIZE_MAX && e.mouseButton.button == sf::Mouse::Left) {
                cells[idx].isPressed = true;
                layoutDirty = true;
                return true;
            }
        }
        else if (e.type == sf::Event::MouseButtonReleased) {
            if (e.mouseButton.button == sf::Mouse::Left) {
                for (auto& cell : cells)
                    cell.isPressed = false;
                layoutDirty = true;
            }
        }
        return false;
    }

    // ?? Отрисовка ??
    void draw(sf::RenderWindow& window) {
        if (layoutDirty)
            rebuildQuads();

        // Один draw-call на все 10 000 прямоугольников
        window.draw(quadArray);

        // Границы: рисуем только если толщина > 0
        if (borderThickness > 0.f) {
            // Лёгкий вариант — рисуем линии сетки через VertexArray
            // (4 вертикали + 4 горизонтали на видимую область)
            // Для 100x100 это 200 линий = 400 вершин — один draw-call
            sf::VertexArray lines(sf::Lines);

            for (size_t c = 0; c <= cols; ++c) {
                float x = panelX + c * cellWidth;
                lines.append(sf::Vertex({ x, panelY }, borderColor));
                lines.append(sf::Vertex({ x, panelY + totalHeight }, borderColor));
            }
            for (size_t r = 0; r <= rows; ++r) {
                float y = panelY + r * cellHeight;
                lines.append(sf::Vertex({ panelX, y }, borderColor));
                lines.append(sf::Vertex({ panelX + totalWidth, y }, borderColor));
            }
            window.draw(lines);
        }

        // Текст — только для ячеек с кастомным текстом
        for (size_t i = 0; i < cells.size(); ++i) {
            if (!cells[i].hasCustomText) continue;

            size_t r = i / cols;
            size_t c = i % cols;
            float x = panelX + c * cellWidth;
            float y = panelY + r * cellHeight;

            renderText.setString(cells[i].text);
            sf::FloatRect tb = renderText.getLocalBounds();
            float textX = x + (cellWidth - tb.width) * 0.5f - tb.left;
            float textY = y + (cellHeight - tb.height) * 0.5f - tb.top;
            renderText.setPosition(textX, textY);
            window.draw(renderText);
        }
    }

    // ?? Управление размером / позицией ??
    void setSize(float w, float h) {
        totalWidth = w;
        totalHeight = h;
        updateCellSize();
        layoutDirty = true;
    }

    void setPosition(float x, float y) {
        panelX = x;
        panelY = y;
        layoutDirty = true;
    }

    // ?? Доступ к "кнопкам" ??
    CellRef getButton(size_t row, size_t col) {
        return CellRef(this, row * cols + col);
    }

    size_t getCols() const { return cols; }
    size_t getRows() const { return rows; }
    size_t getCount() const { return cells.size(); }
};