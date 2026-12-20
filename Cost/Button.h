#pragma once
#include <SFML/Graphics.hpp>
#include "Text.h"

enum class VerticalAlign {
    Top,
    Center,
    Bottom
};

class Button {
private:
    sf::RectangleShape buttonShape;
    float borderThickness;
    sf::Color borderColor;
    sf::Color normalColor;
    sf::Color pressedColor;
    Text label;
    bool isPressed;

    float btnWidth;
    float btnHeight;
    VerticalAlign vAlign;

    // Вспомогательный метод для быстрого получения границ текста
    inline sf::FloatRect getTextBounds() const {
        return label.getTextObject().getLocalBounds();
    }

public:
    // Основной конструктор (std::string)
    Button(float x, float y, float width, float height,
        const std::string& textStr, const sf::Font& font,
        const sf::Color& normalCol = sf::Color::Green,
        const sf::Color& pressedCol = sf::Color::Red,
        float borderThick = 2.0f,
        const sf::Color& borderCol = sf::Color::Black,
        unsigned int textSize = 44,
        const sf::Color& textCol = sf::Color::White)
        : buttonShape(sf::Vector2f(width, height)),
        borderThickness(borderThick),
        borderColor(borderCol),
        normalColor(normalCol),
        pressedColor(pressedCol),
        btnWidth(width),
        btnHeight(height),
        isPressed(false),
        vAlign(VerticalAlign::Center),
        label(textStr, font, textSize, textCol, x, y)
    {
        buttonShape.setPosition(x, y);
        buttonShape.setFillColor(normalColor);
        buttonShape.setOutlineThickness(borderThickness);
        buttonShape.setOutlineColor(borderCol);
        centerText();
    }

    // Конструктор для wchar_t (поддержка русского)
    Button(float x, float y, float width, float height,
        const wchar_t* textStr, const sf::Font& font,
        const sf::Color& normalCol = sf::Color::Green,
        const sf::Color& pressedCol = sf::Color::Red,
        float borderThick = 2.0f,
        const sf::Color& borderCol = sf::Color::Black,
        unsigned int textSize = 44,
        const sf::Color& textCol = sf::Color::White)
        : buttonShape(sf::Vector2f(width, height)),
        borderThickness(borderThick),
        borderColor(borderCol),
        normalColor(normalCol),
        pressedColor(pressedCol),
        btnWidth(width),
        btnHeight(height),
        isPressed(false),
        vAlign(VerticalAlign::Center),
        label(textStr, font, textSize, textCol, x, y)
    {
        buttonShape.setPosition(x, y);
        buttonShape.setFillColor(normalColor);
        buttonShape.setOutlineThickness(borderThickness);
        buttonShape.setOutlineColor(borderCol);
        centerText();
    }

    void centerText() {
        const auto& bounds = getTextBounds();
        const float textWidth = bounds.width;
        const float textHeight = bounds.height;
        // bounds.top почти всегда отрицательный — это смещение базовой линии вверх
        const float baseLineOffset = -bounds.top;

        const sf::Vector2f pos = buttonShape.getPosition();
        const float buttonTop = pos.y;
        const float buttonBottom = buttonTop + btnHeight;

        // Горизонтальное центрирование (всегда по центру)
        const float newX = pos.x + (btnWidth - textWidth) * 0.5f;
        float newY = buttonTop;

        switch (vAlign) {
        case VerticalAlign::Top:
            // Прижимаем верх ограничивающего прямоугольника к верху кнопки + отступ
            newY = buttonTop + 5.0f;
            break;

        case VerticalAlign::Center:
            // Центрируем по видимой высоте текста (с учётом вылета вверх)
            newY = buttonTop + (btnHeight * 0.5f) - ((textHeight + baseLineOffset) * 0.5f);
            break;

        case VerticalAlign::Bottom:
            // Выравниваем по низу видимой части текста (не ограничивающего прямоугольника)
            // Формула: низ кнопки ? отступ ? высота видимого текста
            newY = buttonBottom - 5.0f - textHeight;
            break;
        }

        label.setPosition(newX, newY);
    }

    // Управление выравниванием
    void setVerticalAlign(VerticalAlign align) {
        if (vAlign == align) return; // ничего не меняем, если выравнивание то же
        vAlign = align;
        centerText();
    }

    inline void alignTop() { setVerticalAlign(VerticalAlign::Top); }
    inline void alignCenter() { setVerticalAlign(VerticalAlign::Center); }
    inline void alignBottom() { setVerticalAlign(VerticalAlign::Bottom); }

    // Проверка попадания (hit test) — самый частый вызов, должен быть быстрым
    inline bool contains(const sf::Vector2f& mousePos) const {
        return buttonShape.getGlobalBounds().contains(mousePos);
    }

    bool handleMousePressed(const sf::Vector2f& mousePos, sf::Mouse::Button button) {
        if (button == sf::Mouse::Left && contains(mousePos)) {
            isPressed = true;
            buttonShape.setFillColor(pressedColor);
            return true;
        }
        return false;
    }

    void handleMouseReleased(const sf::Mouse::Button button) {
        if (button == sf::Mouse::Left) {
            isPressed = false;
            buttonShape.setFillColor(normalColor);
        }
    }

    void draw(sf::RenderWindow& window) const {
        window.draw(buttonShape);
        window.draw(label.getTextObject());
    }

    // Изменение размера: обновляем и кнопку, и позицию текста
    void setSize(float width, float height) {
        btnWidth = width;
        btnHeight = height;
        buttonShape.setSize(sf::Vector2f(width, height));
        centerText();
    }

    // Перемещение: двигаем кнопку и пересчитываем позицию текста
    void setPosition(float x, float y) {
        buttonShape.setPosition(x, y);
        centerText();
    }

    void setText(const std::string& str) {
        label.setText(str);
        centerText();
    }

    void setText(const wchar_t* str) {
        label.setText(str);
        centerText();
    }

    float getWidth() const { return btnWidth; }
    float getHeight() const { return btnHeight; }
};
