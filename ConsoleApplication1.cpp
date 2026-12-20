////// ConsoleApplication1.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//////
////
////#pragma once
////#include <iostream>
////#include <clocale>
////#include <string>
////#include <locale>
////#include <SFML/Graphics.hpp>
////#include <SFML/System.hpp>
////#include <SFML/Window.hpp>
////#include <SFML/Graphics.hpp>
////#include <string>
////
////
////#include <vector>
////#include <random>
////#include <algorithm>
////
////#include "windows.h"
////#include "Text.h"
////#include "Button.h"
////#include "Panel.h" 
////#include "World.h" 
////#include "Bot.h" 
//////
//////int main() {
//////
//////sf::RenderWindow window(sf::VideoMode(800, 600), "Адаптивная кнопка");
//////
//////window.setFramerateLimit(60);
//////
//////sf::Font font;
//////if (!font.loadFromFile("ofont.ru_Hirro_Sans.ttf")) {
//////    std::cerr << "Font not found!" << std::endl;
//////    return -1;
//////}
//////
//////// Создаем кнопку с любыми начальными размерами (они будут перезаписаны)
////// Позиция (0,0) тоже временная
////Button btn(200, 200, 200, 320, L"Растягиваюсь", font);
////
////// Функция для пересчета размеров (вынесем логику, чтобы не дублировать код)
//////auto updateButtonLayout = [&btn](sf::Vector2u size) { // <-- Захват btn по ссылке обязателен!
//////
//////    float w = size.x * 0.5f;
//////    float h = size.y * 0.5f;
//////    float x = (size.x - w) / 2.f;
//////    float y = (size.y - h) / 2.f;
//////    //btn.resizeAndMove(x, y, w, h);
//////};
////
////
////// Применяем при старте
//////updateButtonLayout(window.getSize());
////
////while (window.isOpen()) {
////    sf::Event e;
////    while (window.pollEvent(e)) {
////        if (e.type == sf::Event::Closed)
////            window.close();
////
////       
////        ////// Обработка ресайза окна
////        //if (e.type == sf::Event::Resized) {
////        //    const unsigned int w = e.size.width;
////        //    const unsigned int h = e.size.height;
////
////        //    // Пример: кнопка всегда 20% ширины и 8% высоты окна,
////        //    // и всегда по центру экрана
////        //    const float btnW = w * 0.5f;
////        //    const float btnH = h * 0.5f;
////        //    const float btnX = (w - btnW) / 2.0f;
////        //    const float btnY = (h - btnH) / 2.0f;
////
////        //    btn.resizeAndMove(btnX, btnY, btnW, btnH);
////        //}
////
////        if (e.type == sf::Event::MouseButtonPressed) {
////            sf::Vector2i mousePixelPos(e.mouseButton.x, e.mouseButton.y);
////            sf::Vector2f mouseWorldPos = window.mapPixelToCoords(mousePixelPos);
////            if (btn.handleMousePressed(mouseWorldPos, e.mouseButton.button)) {
////                std::cout << "Клик!" << std::endl;
////            }
////        }
////
////        if (e.type == sf::Event::MouseButtonReleased) {
////            btn.handleMouseReleased(e.mouseButton.button);
////        }
////    }
////
////    window.clear(sf::Color::Red);
////    btn.draw(window);
////    window.display();
////}
////
////return 0;
////}
////int main() {
//////    sf::RenderWindow window(sf::VideoMode(800, 600), "SFML Panel Example");
////// 
//////
//////    window.setFramerateLimit(60);
//////
//////    sf::Font font;
//////    if (!font.loadFromFile("ofont.ru_Hirro_Sans.ttf")) {
//////        std::cerr << "Font not found!" << std::endl;
//////        return -1;
//////    }
//////
//////
//////    // Создаем панель 4x3 (4 колонки, 3 строки)
//////    Panel panel(50.f, 50.f, 700.f, 500.f, 100, 100, font);
//////
//////    while (window.isOpen()) {
//////        sf::Event e;
//////        while (window.pollEvent(e)) {
//////            if (e.type == sf::Event::Closed)
//////                window.close();
//////
//////         
//////
//////            // 2. Обработка кликов (панель сама раздает события кнопкам)
//////            panel.handleEvent(e, window);
//////        }
//////
//////        window.clear(sf::Color::Black);
//////        panel.draw(window);
//////        window.display();
//////    }
////
////    return 0;
////}
//// ================== WORLD ==================
//
//
////// Минералы по сегменту: 0–4 → 0, 5→1, 6→2, ..., 12→8
////static int getMineralBonus(int segment) {
////    if (segment < 5) return 0;
////    if (segment > 12) segment = 12;
////    return segment - 4;
////}
////
////
////int main() {
////    SetConsoleOutputCP(CP_UTF8);
////    const int WORLD_ROWS = 130;
////    const int WORLD_COLS = 50;
////    const int CELL_PX_W = 10;
////    const int CELL_PX_H = 8;
////    const int PANEL_W = WORLD_COLS * CELL_PX_W;   // 500
////    const int PANEL_H = WORLD_ROWS * CELL_PX_H;   // 1040
////    const int WINDOW_W = PANEL_W + 200;            // 700
////    const int WINDOW_H = PANEL_H + 20;             // 1060
////
////
////    // --- Окно ---
////    sf::RenderWindow window(sf::VideoMode(WINDOW_W, WINDOW_H), "Bot Simulation");
////    window.setFramerateLimit(30);
////
////    // --- Шрифт ---
////    sf::Font font;
////    bool fontLoaded = false;
////    const char* fontPaths[] = {
////        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
////        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
////        "/usr/share/fonts/TTF/dejavu/DejaVuSans.ttf",
////        "C:/Windows/Fonts/arial.ttf",
////        "/System/Library/Fonts/Helvetica.ttc",
////        "arial.ttf"
////    };
////    for (const char* path : fontPaths) {
////        if (font.loadFromFile("ofont.ru_Hirro_Sans.ttf")) {
////            fontLoaded = true;
////            break;
////        }
////    }
////    if (!fontLoaded) {
////        std::cerr << "Warning: cannot load font" << std::endl;
////    }
////
////    // --- Панель визуализации мира ---
////    // Сетка 50×130, каждая ячейка — клетка мира
////    Panel panel(10, 10, static_cast<float>(PANEL_W), static_cast<float>(PANEL_H),
////        WORLD_COLS, WORLD_ROWS, font, 6,
////        sf::Color(20, 20, 30),
////        sf::Color(20, 20, 30));
////
////    // --- Мир и боты ---
////    World world(WORLD_ROWS, WORLD_COLS);
////    std::vector<Bot> bots;
////    int nextBotId = 0;
////
////    // Создаём бота в центре карты
////    int centerX = WORLD_COLS / 2;   // 25
////    int centerY = WORLD_ROWS / 2;   // 65
////    Bot bot(centerX, centerY, 500, 300, nextBotId++);
////    bot.fillIntellect(1);  // ← было 9
////    bot.setVerbose(true);
////    world.setBotId(centerY, centerX, bot.id);
////    bots.push_back(bot);
////
////    std::cout << "Bot created at (" << centerX << ", " << centerY
////        << ") | intellect = 37 | energy = 500 | minerals = 300" << std::endl;
////    // --- RNG ---
////    std::random_device rd;
////    std::mt19937 rng(rd());
////
////    long long turnCount = 0;
////    bool paused = false;
////    int stepsPerFrame = 1;
////
////    while (window.isOpen()) {
////        sf::Event event;
////        while (window.pollEvent(event)) {
////            if (event.type == sf::Event::Closed)
////                window.close();
////            if (event.type == sf::Event::KeyPressed) {
////                if (event.key.code == sf::Keyboard::Space)
////                    paused = !paused;
////                if (event.key.code == sf::Keyboard::Up)
////                    stepsPerFrame = std::min(stepsPerFrame * 2, 1000);
////                if (event.key.code == sf::Keyboard::Down)
////                    stepsPerFrame = std::max(stepsPerFrame / 2, 1);
////            }
////            panel.handleEvent(event, window);
////        }
////
////        // --- Симуляция ---
////        if (!paused) {
////            for (int s = 0; s < stepsPerFrame; ++s) {
////                ++turnCount;
////                std::vector<Bot> newBots;
////
////                for (size_t i = 0; i < bots.size(); ++i) {
////                    Bot& b = bots[i];
////                    if (!b.isAlive()) continue;
////
////                    // 1. Ход бота: проход по интеллекту
////                    b.takeTurn(world, bots);
////
////                    // 2. Проверка размножения (energy >= 1000)
////                    if (b.isAlive() && b.getEnergy() >= Bot::getReproduceThreshold()) {
////                        Bot child;
////                        int childId = nextBotId++;
////                        auto result = b.reproduce(world, childId, child, rng);
////                        if (result == Bot::REP_SUCCESS) {
////                            newBots.push_back(child);
////                        }
////                    }
////
////                    if (!b.isAlive()) continue;
////
////                    // 3. Минералы по сегменту
////                    int seg = world.getSegment(b.getPosition().y);
////                    int mineralBonus = getMineralBonus(seg);
////                    if (mineralBonus > 0) {
////                        b.addMinerals(mineralBonus);
////                    }
////
////                    // 4. Смерть: энергия 0 → биомасса
////                    if (b.getEnergy() == 0) {
////                        world.setBiomass(b.getPosition().y, b.getPosition().x, true);
////                        world.clearCell(b.getPosition().y, b.getPosition().x);
////                        b.kill();
////                    }
////                }
////
////                // Потомки
////                for (auto& child : newBots) {
////                    bots.push_back(child);
////                }
////
////                // Удаление мёртвых
////                bots.erase(
////                    std::remove_if(bots.begin(), bots.end(),
////                        [](const Bot& b) { return !b.isAlive(); }),
////                    bots.end()
////                );
////            }
////        }
////
////        // --- Обновление цветов панели ---
////        for (int r = 0; r < WORLD_ROWS; ++r) {
////            for (int c = 0; c < WORLD_COLS; ++c) {
////                auto cell = panel.getButton(r, c);
////                int botId = world.getBotId(r, c);
////
////                if (botId != -1) {
////                    // Бот: RGB = хищничество / фотосинтез / минералы
////                    for (const auto& b : bots) {
////                        if (b.id == botId) {
////                            int pred = b.getDiet(Bot::DIET_PREDATION);
////                            int photo = b.getDiet(Bot::DIET_PHOTO);
////                            int miner = b.getDiet(Bot::DIET_MINERAL);
////                            sf::Color botColor(
////                                std::min(255, pred * 2),
////                                std::min(255, photo * 2),
////                                std::min(255, miner * 2)
////                            );
////                            cell.setNormalColor(botColor);
////                            cell.setPressedColor(botColor);
////                            break;
////                        }
////                    }
////                }
////                else if (world.hasBiomass(r, c)) {
////                    // Биомасса — коричневый
////                    cell.setNormalColor(sf::Color(120, 80, 20));
////                    cell.setPressedColor(sf::Color(120, 80, 20));
////                }
////                else {
////                    // Пусто — темнее с глубиной
////                    int seg = world.getSegment(r);
////                    int base = 25 - seg;
////                    if (base < 5) base = 5;
////                    cell.setNormalColor(sf::Color(base, base, base + 10));
////                    cell.setPressedColor(sf::Color(base, base, base + 10));
////                }
////            }
////        }
////
////        // --- Отрисовка ---
////        window.clear(sf::Color::Black);
////        panel.draw(window);
////
////        // Статистика
////        sf::Text stats;
////        stats.setFont(font);
////        stats.setCharacterSize(14);
////        stats.setFillColor(sf::Color::White);
////        stats.setString(
////            "Turn: " + std::to_string(turnCount) +
////            "\nBots: " + std::to_string(bots.size()) +
////            "\nSpeed: " + std::to_string(stepsPerFrame) + "x" +
////            "\n" + (paused ? "[PAUSED]" : "[RUNNING]") +
////            "\n\nSpace: pause" +
////            "\nUp/Down: speed"
////        );
////        stats.setPosition(static_cast<float>(PANEL_W + 20), 10);
////        window.draw(stats);
////
////        window.display();
////    }
////
////    std::cout << "Simulation ended at turn " << turnCount
////        << ", " << bots.size() << " bots alive" << std::endl;
////    return 0;
////}
//
//int nextBotId = 0;
//
//// Заполняем карту 100x100 в шахматном порядке:
//// чётные клетки — боты, нечётные — биомасса.
//#include <SFML/Graphics.hpp>
//#include "Bot.h"
//#include "World.h"
//#include "Panel.h"
//#include "Button.h"
//#include <iostream>
//#include <vector>
//#include <random>
//#include <algorithm>
//#include <numeric>
//#include <string>
//
//static constexpr int MINERAL_TABLE[13] = {
//    0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8
//};
//
//static constexpr size_t INVALID_IDX = static_cast<size_t>(-1);
//
//int main() {
//    const int WORLD_ROWS = 100;
//    const int WORLD_COLS = 100;
//    const int CELL_PX_W = 10;
//    const int CELL_PX_H = 8;
//
//    const int PANEL_W = WORLD_COLS * CELL_PX_W;
//    const int PANEL_H = WORLD_ROWS * CELL_PX_H;
//    const int WINDOW_W = PANEL_W + 220;
//    const int WINDOW_H = PANEL_H + 20;
//
//    sf::RenderWindow window(sf::VideoMode(WINDOW_W, WINDOW_H), "Bot Simulation");
//    window.setFramerateLimit(30);
//
//    // --- Font ---
//    sf::Font font;
//    bool fontLoaded = false;
//    const char* fontPaths[] = {
//        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
//        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
//        "/usr/share/fonts/TTF/dejavu/DejaVuSans.ttf",
//        "C:/Windows/Fonts/arial.ttf",
//        "/System/Library/Fonts/Helvetica.ttc",
//        "arial.ttf"
//    };
//    for (const char* path : fontPaths) {
//        if (font.loadFromFile(path)) {
//            fontLoaded = true;
//            break;
//        }
//    }
//    if (!fontLoaded) {
//        std::cerr << "Warning: cannot load font" << std::endl;
//    }
//
//    // --- Panel ---
//    Panel panel(10, 10, static_cast<float>(PANEL_W), static_cast<float>(PANEL_H),
//        WORLD_COLS, WORLD_ROWS, font, 6,
//        sf::Color(20, 20, 30), sf::Color(20, 20, 30));
//
//    // --- Visualisation button ---
//    const float BTN_X = static_cast<float>(PANEL_W + 20);
//    const float BTN_Y = 10.0f;
//    const float BTN_W = 180.0f;
//    const float BTN_H = 50.0f;
//
//    Button toggleVisualBtn(
//        BTN_X, BTN_Y, BTN_W, BTN_H,
//        L"Визуализация: ВКЛ",
//        font,
//        sf::Color(40, 160, 40),
//        sf::Color(160, 40, 40),
//        2.0f, sf::Color::Black, 16, sf::Color::White
//    );
//    bool showWorld = true;
//
//    // --- World and bots ---
//    World world(WORLD_ROWS, WORLD_COLS);
//    std::vector<Bot> bots;
//    bots.reserve(10000);
//
//    int nextBotId = 0;
//
//    // Заполняем карту 100x100 в шахматном порядке:
//    // чётные клетки — боты, нечётные — биомасса.
//    for (int r = 0; r < WORLD_ROWS; ++r) {
//        for (int c = 0; c < WORLD_COLS; ++c) {
//            if ((r + c) % 2 == 0) {
//                Bot bot(c, r, 990, 0, nextBotId++);
//                bot.fillIntellect(32);
//
//                world.setBotId(r, c, bot.id);
//                bots.push_back(std::move(bot));
//            }
//            else {
//                world.setBiomass(r, c, true);
//            }
//        }
//    }
//
//    std::random_device rd;
//    std::mt19937 rng(rd());
//
//    long long turnCount = 0;
//    bool maxSpeed = false;
//    bool paused = false;
//    sf::Clock tpsClock;
//    int tpsTurnCounter = 0;
//    int currentTps = 0;
//    int stepsPerFrame = 1;
//
//    // Pre-calculated segment colours
//    sf::Color segColors[13];
//    for (int s = 0; s < 13; ++s) {
//        int base = 25 - s;
//        if (base < 5) base = 5;
//        segColors[s] = sf::Color(base, base, base + 10);
//    }
//    const sf::Color biomassColor(120, 80, 20);
//
//    // Stats text (created once)
//    sf::Text stats;
//    stats.setFont(font);
//    stats.setCharacterSize(14);
//    stats.setFillColor(sf::Color::White);
//    stats.setPosition(static_cast<float>(PANEL_W + 20), 70);
//
//    // --- Reusable buffers (allocated once) ---
//    std::vector<size_t> botIndex;
//    std::vector<int> indexedBotIds; // Только ID, записанные при предыдущей перестройке индекса.
//    std::vector<size_t> turnOrder; // Shuffle indices instead of moving whole Bot objects.
//    std::vector<Bot> newBots;
//    newBots.reserve(1024);
//
//    // Обновляем только ранее использованные ID, а не весь диапазон [0, nextBotId).
//    // Это избегает дорогого O(nextBotId) std::fill_n при постоянно растущих ID.
//    auto rebuildBotIndex = [&]() {
//        if (botIndex.size() < static_cast<size_t>(nextBotId))
//            botIndex.resize(static_cast<size_t>(nextBotId), INVALID_IDX);
//
//        for (int id : indexedBotIds) {
//            if (id >= 0 && static_cast<size_t>(id) < botIndex.size())
//                botIndex[static_cast<size_t>(id)] = INVALID_IDX;
//        }
//        indexedBotIds.clear();
//
//        indexedBotIds.reserve(bots.size());
//        for (size_t i = 0; i < bots.size(); ++i) {
//            const int id = bots[i].id;
//            if (id < 0) continue;
//            if (static_cast<size_t>(id) >= botIndex.size())
//                botIndex.resize(static_cast<size_t>(id) + 1, INVALID_IDX);
//            botIndex[static_cast<size_t>(id)] = i;
//            indexedBotIds.push_back(id);
//        }
//    };
//
//    // --- Lambda: one simulation turn ---
//    auto simulateTurn = [&]() {
//        ++turnCount;
//        ++tpsTurnCounter;
//
//        // Randomize iteration order without shuffling/moving the Bot objects.
//        turnOrder.resize(bots.size());
//        std::iota(turnOrder.begin(), turnOrder.end(), size_t{ 0 });
//        std::shuffle(turnOrder.begin(), turnOrder.end(), rng);
//
//        // Rebuild flat botIndex without clearing every historical ID.
//        rebuildBotIndex();
//
//        newBots.clear();
//
//        const size_t botCount = bots.size();
//        for (size_t order = 0; order < botCount; ++order) {
//            Bot& b = bots[turnOrder[order]];
//            if (!b.isAlive()) continue;
//
//            b.takeTurn(world, bots, newBots, nextBotId, rng, botIndex);
//            if (!b.isAlive()) continue;
//
//            // Auto-reproduce
//            if (b.getEnergy() >= 1000) {
//                int childId = nextBotId++;
//                // Build directly in newBots; remove the slot if reproduction fails.
//                newBots.emplace_back();
//                auto result = b.reproduce(world, childId, newBots.back(), rng);
//                if (result != Bot::REP_SUCCESS)
//                    newBots.pop_back();
//            }
//            if (!b.isAlive()) continue;
//
//            // Minerals
//            const auto& bpos = b.getPosition();
//            int seg = world.getSegment(bpos.y);
//            if (seg >= 0 && seg <= 12) {
//                int bonus = MINERAL_TABLE[seg];
//                if (bonus > 0)
//                    b.addMinerals(bonus);
//            }
//
//            // Death
//            if (b.getEnergy() == 0) {
//                world.setBiomass(bpos.y, bpos.x, true);
//                world.clearCell(bpos.y, bpos.x);
//                b.kill();
//            }
//        }
//
//        // Add offspring
//        for (auto& child : newBots)
//            bots.push_back(std::move(child));
//
//        // Remove dead: swap-and-pop
//        // (order irrelevant: every turn starts with shuffle)
//        size_t i = 0;
//        while (i < bots.size()) {
//            if (!bots[i].isAlive()) {
//                bots[i] = std::move(bots.back());
//                bots.pop_back();
//            }
//            else {
//                ++i;
//            }
//        }
//    };
//
//    while (window.isOpen()) {
//        sf::Event event;
//        while (window.pollEvent(event)) {
//            if (event.type == sf::Event::Closed)
//                window.close();
//
//            if (event.type == sf::Event::KeyPressed) {
//                if (event.key.code == sf::Keyboard::Space)
//                    paused = !paused;
//                if (event.key.code == sf::Keyboard::Up)
//                    stepsPerFrame = std::min(stepsPerFrame * 2, 1000);
//                if (event.key.code == sf::Keyboard::Down)
//                    stepsPerFrame = std::max(stepsPerFrame / 2, 1);
//                if (event.key.code == sf::Keyboard::M) {
//                    maxSpeed = !maxSpeed;
//                    if (maxSpeed) {
//                        showWorld = false;
//                        window.setFramerateLimit(0);
//                    }
//                    else {
//                        window.setFramerateLimit(30);
//                    }
//                }
//            }
//
//            if (event.type == sf::Event::MouseButtonPressed) {
//                sf::Vector2f mousePos = window.mapPixelToCoords(
//                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
//                if (event.mouseButton.button == sf::Mouse::Left) {
//                    if (toggleVisualBtn.handleMousePressed(mousePos, event.mouseButton.button)) {
//                        showWorld = !showWorld;
//                        toggleVisualBtn.setText(showWorld ? L"Визуализация: ВКЛ"
//                            : L"Визуализация: ВЫКЛ");
//                    }
//                }
//            }
//
//            if (event.type == sf::Event::MouseButtonReleased) {
//                toggleVisualBtn.handleMouseReleased(event.mouseButton.button);
//            }
//
//            if (showWorld) {
//                panel.handleEvent(event, window);
//            }
//        }
//
//        // --- Simulation ---
//        if (!paused) {
//            if (maxSpeed) {
//                sf::Clock frameClock;
//                while (frameClock.getElapsedTime().asMilliseconds() < 16) {
//                    for (int s = 0; s < 10; ++s)
//                        simulateTurn();
//
//                    sf::Event ev;
//                    while (window.pollEvent(ev)) {
//                        if (ev.type == sf::Event::Closed) window.close();
//                        if (ev.type == sf::Event::KeyPressed &&
//                            ev.key.code == sf::Keyboard::M) {
//                            maxSpeed = false;
//                            window.setFramerateLimit(30);
//                            goto exitMaxSpeed;
//                        }
//                        if (ev.type == sf::Event::KeyPressed &&
//                            ev.key.code == sf::Keyboard::Space) {
//                            paused = true;
//                            goto exitMaxSpeed;
//                        }
//                    }
//                }
//            exitMaxSpeed:;
//            }
//            else {
//                for (int s = 0; s < stepsPerFrame; ++s)
//                    simulateTurn();
//            }
//        }
//
//        if (tpsClock.getElapsedTime().asSeconds() >= 1.0f) {
//            currentTps = tpsTurnCounter / static_cast<int>(tpsClock.getElapsedTime().asSeconds());
//            tpsTurnCounter = 0;
//            tpsClock.restart();
//        }
//
//        // --- Render ---
//        window.clear(sf::Color::Black);
//        toggleVisualBtn.draw(window);
//
//        if (showWorld) {
//            // Refresh indices after deaths, swap-and-pop and reproduction.
//            rebuildBotIndex();
//
//            for (int r = 0; r < WORLD_ROWS; ++r) {
//                int seg = world.getSegment(r);
//                sf::Color bgColor = (seg >= 0 && seg <= 12) ? segColors[seg]
//                    : sf::Color(20, 20, 30);
//                for (int c = 0; c < WORLD_COLS; ++c) {
//                    auto cell = panel.getButton(r, c);
//                    int botId = world.getBotId(r, c);
//
//                    if (botId != -1) {
//                        size_t idx = (botId < (int)botIndex.size()) ? botIndex[botId]
//                            : INVALID_IDX;
//                        if (idx != INVALID_IDX && idx < bots.size() && bots[idx].isAlive()) {
//                            const Bot& b = bots[idx];
//                            sf::Color botColor(
//                                std::min(255, b.getDiet(Bot::DIET_PREDATION) * 2),
//                                std::min(255, b.getDiet(Bot::DIET_PHOTO) * 2),
//                                std::min(255, b.getDiet(Bot::DIET_MINERAL) * 2)
//                            );
//                            cell.setNormalColor(botColor);
//                            cell.setPressedColor(botColor);
//                            continue;
//                        }
//                    }
//
//                    if (world.hasBiomass(r, c)) {
//                        cell.setNormalColor(biomassColor);
//                        cell.setPressedColor(biomassColor);
//                    }
//                    else {
//                        cell.setNormalColor(bgColor);
//                        cell.setPressedColor(bgColor);
//                    }
//                }
//            }
//            panel.draw(window);
//        }
//
//        // Stats
//        stats.setString(
//            "Turn: " + std::to_string(turnCount) +
//            "\nBots: " + std::to_string(bots.size()) +
//            "\nSpeed: " + (maxSpeed ? "MAX" : std::to_string(stepsPerFrame) + "x") +
//            "\nTPS: " + std::to_string(currentTps) +
//            "\n" + (paused ? "[PAUSED]" : (maxSpeed ? "[MAX SPEED]" : "[RUNNING]")) +
//            "\nVisual: " + (showWorld ? "ON" : "OFF") +
//            "\n\nSpace: pause" +
//            "\nUp/Down: speed" +
//            "\nM: max speed" +
//            "\nButton: toggle"
//        );
//        window.draw(stats);
//        window.display();
//    }
//
//    std::cout << "Simulation ended at turn " << turnCount
//        << ", " << bots.size() << " bots alive" << std::endl;
//    return 0;
//}
