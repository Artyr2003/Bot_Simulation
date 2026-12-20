#pragma once
#include <SFML/Graphics.hpp>
#include <string>

class Text {
private:
    sf::Text textObj;

public:
    // Конструктор для std::string (английский текст)
    Text(const std::string& str, const sf::Font& f,
        unsigned int size = 24,
        const sf::Color& col = sf::Color::White,
        float posX = 0.f, float posY = 0.f)
        : textObj() {
        textObj.setFont(f);
        textObj.setString(str);
        textObj.setCharacterSize(size);
        textObj.setFillColor(col);
        textObj.setPosition(posX, posY);
    }

    // Конструктор для wchar_t (русский текст)
    Text(const wchar_t* str, const sf::Font& f,
        unsigned int size = 24,
        const sf::Color& col = sf::Color::White,
        float posX = 0.f, float posY = 0.f)
        : textObj() {
        textObj.setFont(f);
        textObj.setString(str);  // SFML корректно принимает const wchar_t*
        textObj.setCharacterSize(size);
        textObj.setFillColor(col);
        textObj.setPosition(posX, posY);
    }

    // Единый сеттер текста: перегружаем для обоих типов
    inline void setText(const std::string& str) {
        textObj.setString(str);
    }

    inline void setText(const wchar_t* str) {
        textObj.setString(str);
    }

    inline void setColor(const sf::Color& col) {
        textObj.setFillColor(col);
    }

    inline void setSize(unsigned int size) {
        textObj.setCharacterSize(size);
    }

    inline void setPosition(float posX, float posY) {
        textObj.setPosition(posX, posY);
    }

    // Геттеры
    inline const sf::Text& getTextObject() const {
        return textObj;
    }

    inline float getX() const {
        return textObj.getPosition().x;
    }

    inline float getY() const {
        return textObj.getPosition().y;
    }

    // Полезно для проверки границ текста (например, для центрирования в Button)
    inline sf::FloatRect getLocalBounds() const {
        return textObj.getLocalBounds();
    }
};