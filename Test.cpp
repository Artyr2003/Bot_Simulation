#include <SFML/Graphics.hpp>
#include "Bot.h"
#include "World.h"
#include "Panel.h"
#include "Button.h"

#include "BotDatabase.h"
#include "GeneticsAnalyzer.h"
#include <filesystem>
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <numeric>
#include <string>

static constexpr int MINERAL_TABLE[13] = {
    0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8
};

static constexpr size_t INVALID_IDX = static_cast<size_t>(-1);

int main() {
    const int WORLD_ROWS = 100;
    const int WORLD_COLS = 100;
    const int CELL_PX_W = 10;
    const int CELL_PX_H = 8;

    const int PANEL_W = WORLD_COLS * CELL_PX_W;
    const int PANEL_H = WORLD_ROWS * CELL_PX_H;
    const int WINDOW_W = PANEL_W + 220;
    const int WINDOW_H = PANEL_H + 20;

    sf::RenderWindow window(sf::VideoMode(WINDOW_W, WINDOW_H), "Bot Simulation");
    window.setFramerateLimit(30);

    // --- Font ---
    sf::Font font;
    bool fontLoaded = false;
    const char* fontPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/dejavu/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "arial.ttf"
    };
    for (const char* path : fontPaths) {
        if (font.loadFromFile(path)) {
            fontLoaded = true;
            break;
        }
    }
    if (!fontLoaded) {
        std::cerr << "Warning: cannot load font" << std::endl;
    }

    // --- Panel ---
    Panel panel(10, 10, static_cast<float>(PANEL_W), static_cast<float>(PANEL_H),
        WORLD_COLS, WORLD_ROWS, font, 6,
        sf::Color(20, 20, 30), sf::Color(20, 20, 30));

    // --- Visualisation button ---
    const float BTN_X = static_cast<float>(PANEL_W + 20);
    const float BTN_Y = 10.0f;
    const float BTN_W = 180.0f;
    const float BTN_H = 50.0f;

    Button toggleVisualBtn(
        BTN_X, BTN_Y, BTN_W, BTN_H,
        L"\u0412\u0438\u0437\u0443\u0430\u043B\u0438\u0437\u0430\u0446\u0438\u044F\u003A\u0020\u0412\u041A\u041B",
        font,
        sf::Color(40, 160, 40),
        sf::Color(160, 40, 40),
        2.0f, sf::Color::Black, 16, sf::Color::White
    );
    bool showWorld = true;

    // --- Export to SQLite button ---
    Button exportBotsBtn(
        BTN_X, BTN_Y + 60.0f, BTN_W, BTN_H,
        L"\u042D\u043A\u0441\u043F\u043E\u0440\u0442\u0020\u0432\u0020\u0411\u0414",
        font,
        sf::Color(45, 90, 170),
        sf::Color(25, 55, 110),
        2.0f, sf::Color::Black, 16, sf::Color::White
    );
    std::string exportStatus = "DB: not exported";

    // --- Analysis mode button (Этап 4) ---
    Button analysisBtn(
        BTN_X, BTN_Y + 120.0f, BTN_W, BTN_H,
        L"\u0410\u043D\u0430\u043B\u0438\u0437\u003A\u0020\u0412\u042B\u041A\u041B",
        font,
        sf::Color(140, 60, 160),
        sf::Color(80, 30, 95),
        2.0f, sf::Color::Black, 16, sf::Color::White
    );
    bool analysisMode = false;
    bool pendingExport = false;  // флаг выгрузки на 10 000-х ходах (обработка — Этап 5)
    long long pendingExportTurn = -1;  // ход, на котором выставлен флаг

    // --- World and bots ---
    World world(WORLD_ROWS, WORLD_COLS);
    std::vector<Bot> bots;
    bots.reserve(10000);

    int nextBotId = 0;
    int centerX = WORLD_COLS / 2;
    int centerY = WORLD_ROWS / 2;

    Bot bot(centerX, centerY, 500, 500, nextBotId++);
    bot.fillIntellect(9);
    bot.setVerbose(true);
    world.setBotId(centerY, centerX, bot.id);
    bots.push_back(std::move(bot));

    std::random_device rd;
    std::mt19937 rng(rd());

    long long turnCount = 0;
    int analysisCycle = 0;   // номер цикла между перезапусками
    bool maxSpeed = false;
    bool paused = false;
    sf::Clock tpsClock;
    int tpsTurnCounter = 0;
    int currentTps = 0;
    int stepsPerFrame = 1;

    // Pre-calculated segment colours
    sf::Color segColors[13];
    for (int s = 0; s < 13; ++s) {
        int base = 25 - s;
        if (base < 5) base = 5;
        segColors[s] = sf::Color(base, base, base + 10);
    }
    const sf::Color biomassColor(120, 80, 20);

    // Stats text (created once)
    sf::Text stats;
    stats.setFont(font);
    stats.setCharacterSize(14);
    stats.setFillColor(sf::Color::White);
    stats.setPosition(static_cast<float>(PANEL_W + 20), 200);

    // --- Reusable buffers (allocated once) ---
    std::vector<size_t> botIndex;
    std::vector<size_t> turnOrder; // Shuffle indices instead of moving whole Bot objects.
    std::vector<Bot> newBots;
    newBots.reserve(1024);

    // --- Lambda: one simulation turn ---
    auto simulateTurn = [&]() {
        ++turnCount;
        ++tpsTurnCounter;

        // Режим анализа: запрос выгрузки на каждом 10 000-м ходе.
        // Сама выгрузка и скриншот выполняются в цикле рендера (Этап 5).
        if (analysisMode && turnCount % 10000 == 0) {
            pendingExport = true;
            pendingExportTurn = turnCount;
        }

        // Randomize iteration order without shuffling/moving the Bot objects.
        turnOrder.resize(bots.size());
        std::iota(turnOrder.begin(), turnOrder.end(), size_t{ 0 });
        std::shuffle(turnOrder.begin(), turnOrder.end(), rng);

        // Rebuild flat botIndex: O(nextBotId) fill + O(n) populate
        if (botIndex.size() <= static_cast<size_t>(nextBotId))
            botIndex.resize(nextBotId + 1, INVALID_IDX);
        std::fill_n(botIndex.begin(), nextBotId, INVALID_IDX);
        for (size_t i = 0; i < bots.size(); ++i)
            botIndex[bots[i].id] = i;

        newBots.clear();

        const size_t botCount = bots.size();
        for (size_t order = 0; order < botCount; ++order) {
            Bot& b = bots[turnOrder[order]];
            if (!b.isAlive()) continue;

            b.takeTurn(world, bots, newBots, nextBotId, rng, botIndex);
            if (!b.isAlive()) continue;

            // Auto-reproduce
            if (b.getEnergy() >= 1000) {
                int childId = nextBotId++;
                // Build directly in newBots; remove the slot if reproduction fails.
                newBots.emplace_back();
                auto result = b.reproduce(world, childId, newBots.back(), rng);
                if (result != Bot::REP_SUCCESS)
                    newBots.pop_back();
            }
            if (!b.isAlive()) continue;

            // Minerals
            const auto& bpos = b.getPosition();
            int seg = world.getSegment(bpos.y);
            if (seg >= 0 && seg <= 12) {
                int bonus = MINERAL_TABLE[seg];
                if (bonus > 0)
                    b.addMinerals(bonus);
            }

            // Death
            if (b.getEnergy() == 0) {
                world.setBiomass(bpos.y, bpos.x, true);
                world.clearCell(bpos.y, bpos.x);
                b.kill();
            }
        }

        // Add offspring
        for (auto& child : newBots)
            bots.push_back(std::move(child));

        // Remove dead: swap-and-pop
        // (order irrelevant: every turn starts with shuffle)
        size_t i = 0;
        while (i < bots.size()) {
            if (!bots[i].isAlive()) {
                bots[i] = std::move(bots.back());
                bots.pop_back();
            }
            else {
                ++i;
            }
        }
    };

    // --- Рендер одного кадра (вынесено для скриншотов) ---
    auto renderFrame = [&]() {
        window.clear(sf::Color::Black);
        toggleVisualBtn.draw(window);
        exportBotsBtn.draw(window);
        analysisBtn.draw(window);

        if (showWorld) {
            // Rebuild flat index for rendering
            if (botIndex.size() <= static_cast<size_t>(nextBotId))
                botIndex.resize(nextBotId + 1, INVALID_IDX);
            std::fill_n(botIndex.begin(), nextBotId, INVALID_IDX);
            for (size_t i = 0; i < bots.size(); ++i)
                botIndex[bots[i].id] = i;

            for (int r = 0; r < WORLD_ROWS; ++r) {
                int seg = world.getSegment(r);
                sf::Color bgColor = (seg >= 0 && seg <= 12) ? segColors[seg]
                    : sf::Color(20, 20, 30);
                for (int c = 0; c < WORLD_COLS; ++c) {
                    auto cell = panel.getButton(r, c);
                    int botId = world.getBotId(r, c);

                    if (botId != -1) {
                        size_t idx = (botId < (int)botIndex.size()) ? botIndex[botId]
                            : INVALID_IDX;
                        if (idx != INVALID_IDX && idx < bots.size() && bots[idx].isAlive()) {
                            const Bot& b = bots[idx];
                            sf::Color botColor(
                                std::min(255, b.getDiet(Bot::DIET_PREDATION) * 2),
                                std::min(255, b.getDiet(Bot::DIET_PHOTO) * 2),
                                std::min(255, b.getDiet(Bot::DIET_MINERAL) * 2)
                            );
                            cell.setNormalColor(botColor);
                            cell.setPressedColor(botColor);
                            continue;
                        }
                    }

                    if (world.hasBiomass(r, c)) {
                        cell.setNormalColor(biomassColor);
                        cell.setPressedColor(biomassColor);
                    }
                    else {
                        cell.setNormalColor(bgColor);
                        cell.setPressedColor(bgColor);
                    }
                }
            }
            panel.draw(window);
        }

        // Stats
        stats.setString(
            "Turn: " + std::to_string(turnCount) +
            "\nBots: " + std::to_string(bots.size()) +
            "\nSpeed: " + (maxSpeed ? "MAX" : std::to_string(stepsPerFrame) + "x") +
            "\nTPS: " + std::to_string(currentTps) +
            "\n" + (paused ? "[PAUSED]" : (maxSpeed ? "[MAX SPEED]" : "[RUNNING]")) +
            "\nVisual: " + (showWorld ? "ON" : "OFF") +
            "\nAnalysis: " + (analysisMode ? "ON" : "OFF") +
            "\nKin threshold: " + std::to_string(Bot::getRelativeThreshold()) +
            "\nCycle: " + std::to_string(analysisCycle) +
            "\n" + exportStatus +
            "\n\nSpace: pause" +
            "\nUp/Down: speed" +
            "\nM: max speed" +
            "\nButton: toggle"
        );
        window.draw(stats);
    };

    // --- Обработка выгрузки и перезапуска (Этапы 5-6) ---
    // Вызывается сразу после хода, выставившего pendingExport:
    // выгрузка и перезапуск привязаны к точному номеру хода даже
    // в режиме максимальной скорости, где за один кадр симуляция
    // проходит несколько границ 10 000.
    auto processAnalysisExport = [&]() {
        pendingExport = false;
        pendingExportTurn = -1;
        pendingExport = false;
        const bool prevShowWorld = showWorld;
        const bool prevPaused = paused;

        try {
            // 1. Выгрузка ботов в bots.db (export_id инкрементируется внутри)
            sqlite3_int64 exportId = 0;
            const int saved = BotDatabase::exportSnapshot("bots.db", bots, &exportId);

            // 2. Группы в genetics.db — тот же export_id читается из bots.db
            const auto groups = GeneticsAnalyzer::analyze(bots);
            GeneticsDatabase::exportGroups("genetics.db", "bots.db",
                turnCount, Bot::getRelativeThreshold(), groups, saved);

            // 3. Скриншот: 10 кадров визуализации, чтобы окно
            // успело перерисоваться и кадр попал в захват
            showWorld = true;
            for (int shotFrame = 0; shotFrame < 10; ++shotFrame) {
                renderFrame();
                window.display();
                sf::sleep(sf::milliseconds(30));
            }

            std::filesystem::create_directories("shots");
            const std::string shotName =
                "shots/shot_export" + std::to_string(exportId) +
                "_turn" + std::to_string(turnCount) + ".png";
            sf::Texture tex;
            tex.create(window.getSize().x, window.getSize().y);
            tex.update(window);
            tex.copyToImage().saveToFile(shotName);

            exportStatus = "Export #" + std::to_string(exportId) + ": " +
                std::to_string(saved) + " bots, " +
                std::to_string(groups.size()) + " groups";
            std::cout << exportStatus << " -> " << shotName << std::endl;

            // 4. Перезапуск на 30 000-м ходе — ПОСЛЕ выгрузки и скриншота
            if (turnCount % 30000 == 0) {
                bots.clear();
                world = World(WORLD_ROWS, WORLD_COLS);   // чистые grid и biomass
                nextBotId = 0;

                Bot starter(centerX, centerY, 500, 500, nextBotId++);
                starter.fillIntellect(9);
                starter.setVerbose(true);
                world.setBotId(centerY, centerX, starter.id);
                bots.push_back(std::move(starter));

                turnCount = 0;   // отсчёт ходов цикла заново
                rng.seed(rd());  // новая последовательность мутаций

                // Цикл порога родства: 2,3,...,10,1,2,...
                const int t = Bot::getRelativeThreshold();
                Bot::setRelativeThreshold(t >= 10 ? 1 : t + 1);
                ++analysisCycle;
            }
        }
        catch (const std::exception& e) {
            exportStatus = std::string("Analysis error: ") + e.what();
            std::cerr << exportStatus << std::endl;
        }

        // 5. Восстановление прежнего состояния визуализации и паузы
        showWorld = prevShowWorld;
        paused = prevPaused;
    };

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Space)
                    paused = !paused;
                if (event.key.code == sf::Keyboard::Up)
                    stepsPerFrame = std::min(stepsPerFrame * 2, 1000);
                if (event.key.code == sf::Keyboard::Down)
                    stepsPerFrame = std::max(stepsPerFrame / 2, 1);
                if (event.key.code == sf::Keyboard::M) {
                    maxSpeed = !maxSpeed;
                    if (maxSpeed) {
                        showWorld = false;
                        window.setFramerateLimit(0);
                    }
                    else {
                        window.setFramerateLimit(30);
                    }
                }
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                sf::Vector2f mousePos = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
                if (event.mouseButton.button == sf::Mouse::Left) {
                    if (toggleVisualBtn.handleMousePressed(mousePos, event.mouseButton.button)) {
                        showWorld = !showWorld;
                        toggleVisualBtn.setText(showWorld ? L"\u0412\u0438\u0437\u0443\u0430\u043B\u0438\u0437\u0430\u0446\u0438\u044F\u003A\u0020\u0412\u041A\u041B"
                            : L"\u0412\u0438\u0437\u0443\u0430\u043B\u0438\u0437\u0430\u0446\u0438\u044F\u003A\u0020\u0412\u042B\u041A\u041B");
                    }
                    if (exportBotsBtn.handleMousePressed(mousePos, event.mouseButton.button)) {
                        try {
                            const int saved = BotDatabase::exportSnapshot("bots.db", bots);
                            exportStatus = "DB: saved " + std::to_string(saved) + " bots";
                        }
                        catch (const std::exception& e) {
                            exportStatus = std::string("DB error: ") + e.what();
                            std::cerr << exportStatus << std::endl;
                        }
                    }
                    if (analysisBtn.handleMousePressed(mousePos, event.mouseButton.button)) {
                        analysisMode = !analysisMode;
                        analysisBtn.setText(analysisMode ? L"\u0410\u043D\u0430\u043B\u0438\u0437\u003A\u0020\u0412\u041A\u041B" : L"\u0410\u043D\u0430\u043B\u0438\u0437\u003A\u0020\u0412\u042B\u041A\u041B");
                    }
                }
            }

            if (event.type == sf::Event::MouseButtonReleased) {
                toggleVisualBtn.handleMouseReleased(event.mouseButton.button);
                exportBotsBtn.handleMouseReleased(event.mouseButton.button);
                analysisBtn.handleMouseReleased(event.mouseButton.button);
            }

            if (showWorld) {
                panel.handleEvent(event, window);
            }
        }

        // --- Simulation ---
        if (!paused) {
            if (maxSpeed) {
                sf::Clock frameClock;
                while (frameClock.getElapsedTime().asMilliseconds() < 16) {
                    for (int s = 0; s < 10; ++s) {
                        simulateTurn();
                        if (pendingExport) processAnalysisExport();
                    }

                    sf::Event ev;
                    while (window.pollEvent(ev)) {
                        if (ev.type == sf::Event::Closed) window.close();
                        if (ev.type == sf::Event::KeyPressed &&
                            ev.key.code == sf::Keyboard::M) {
                            maxSpeed = false;
                            window.setFramerateLimit(30);
                            goto exitMaxSpeed;
                        }
                        if (ev.type == sf::Event::KeyPressed &&
                            ev.key.code == sf::Keyboard::Space) {
                            paused = true;
                            goto exitMaxSpeed;
                        }
                    }
                }
            exitMaxSpeed:;
            }
            else {
                for (int s = 0; s < stepsPerFrame; ++s) {
                    simulateTurn();
                    if (pendingExport) processAnalysisExport();
                }
            }
        }

        if (tpsClock.getElapsedTime().asSeconds() >= 1.0f) {
            currentTps = tpsTurnCounter / static_cast<int>(tpsClock.getElapsedTime().asSeconds());
            tpsTurnCounter = 0;
            tpsClock.restart();
        }

        // Выгрузка/перезапуск обрабатываются сразу после хода,
        // выставившего pendingExport (processAnalysisExport).

        // --- Render ---
        renderFrame();
        window.display();
    }

    std::cout << "Simulation ended at turn " << turnCount
        << ", " << bots.size() << " bots alive" << std::endl;
    return 0;
}
