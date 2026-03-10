#include <SFML/Graphics.hpp>
#include <fmt/core.h>
#include <vector>
#include <string>
#include <fstream>
#include <random>
#include <algorithm>

struct Word {
    std::string text;
    sf::Text drawable;
    float speed;

    Word(const std::string& str, const sf::Font& font, float y, float speed, sf::Color color, unsigned int size)
    : text(str), drawable(font, str, size), speed(speed) {
        drawable.setFillColor(color);
        drawable.setPosition(sf::Vector2f{0.f, y});
    }

    void update(float dt) {
        drawable.move(sf::Vector2f{speed * dt, 0.f});
    }

    float rightEdge() const {
        return drawable.getPosition().x + drawable.getGlobalBounds().size.x;
    }
};

std::vector<std::string> loadWordsFromFile(const std::string& path) {
    std::vector<std::string> result;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            result.push_back(line);
        }
    }
    return result;
}

std::vector<int> loadHighScores(const std::string& path) {
    std::ifstream file(path);
    std::vector<int> scores;
    int s;
    while (file >> s) {
        scores.push_back(s);
    }
    std::ranges::sort(scores, std::greater<>());
    if (scores.size() > 5) scores.resize(5);
    return scores;
}

void saveScore(const std::string& path, int score) {
    std::ofstream file(path, std::ios::app);
    file << score << '\n';
}

enum class AppState { Menu, Game, Settings };
AppState appState = AppState::Menu;

auto main() -> int {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;
    auto videoMode = sf::VideoMode::getDesktopMode();
    float screenWidth = static_cast<float>(videoMode.size.x);

    sf::RenderWindow window(
        videoMode,
        "MonkeyTyper - Word Movement",
        sf::State::Fullscreen,
        settings
    );
    window.setFramerateLimit(60);

    sf::Font font1, font2, font3;
    if (!font1.openFromFile("assets/DejaVuSans.ttf")) {
        fmt::print(stderr, "Failed to load DejaVuSans.ttf\n");
        return 1;
    }
    if (!font2.openFromFile("assets/Roboto.ttf")) {
        fmt::print(stderr, "Failed to load Roboto.ttf\n");
        return 1;
    }
    if (!font3.openFromFile("assets/AncizarSans.ttf")) {
        fmt::print(stderr, "Failed to load AncizarSans.ttf\n");
        return 1;
    }


    sf::Font* activefont = &font1;


    auto wordList = loadWordsFromFile("assets/wordlist.txt");
    if (wordList.empty()) {
        fmt::print(stderr, "Word list is empty or missing\n");
        return 1;
    }

    std::vector<Word> words;
    std::mt19937 rng(std::random_device{}());

    constexpr float scoreAreaHeight = 60.f;
    constexpr float padding = 10.f;
    constexpr float inputBufferZone = 50.f;

    sf::Text scoreText(*activefont, "Score: 0", 36);
    scoreText.setFillColor(sf::Color::Yellow);
    scoreText.setPosition(sf::Vector2f{20.f, 10.f});

    sf::Text livesText(*activefont, "", 36);
    livesText.setFillColor(sf::Color::Red);

    sf::Text inputText(*activefont, "''", 36);
    inputText.setFillColor(sf::Color::Cyan);

    sf::Text gameOverText(*activefont, "GAME OVER", 64);
    gameOverText.setFillColor(sf::Color::Red);
    auto goBounds = gameOverText.getLocalBounds();
    gameOverText.setOrigin(goBounds.position + goBounds.size / 2.f);
    gameOverText.setPosition(sf::Vector2f{
        static_cast<float>(videoMode.size.x) / 2.f,
        100.f
    });

    sf::Text bestScoresLabel(*activefont, "Best scores:",  40);
    bestScoresLabel.setFillColor(sf::Color{255, 215, 0});
    auto labelBounds = bestScoresLabel.getLocalBounds();
    bestScoresLabel.setOrigin(labelBounds.position + labelBounds.size / 2.f);
    bestScoresLabel.setPosition(sf::Vector2f{
        static_cast<float>(videoMode.size.x) / 2.f,
        220.f
    });

    std::vector<sf::Text> highScoreTexts;

    sf::RectangleShape restartButton;
    sf::Text restartText(*activefont, "RESTART", 28);
    restartButton.setSize({220.f, 60.f});
    restartButton.setFillColor(sf::Color{0, 180, 0});
    restartButton.setOrigin(restartButton.getSize() / 2.f);
    restartButton.setPosition({
        static_cast<float>(videoMode.size.x) / 2.f,
        static_cast<float>(videoMode.size.y) * 0.75f
    });

    restartText.setFont(*activefont);
    restartText.setFillColor(sf::Color::White);
    auto restartBounds = restartText.getLocalBounds();
    restartText.setOrigin(restartBounds.position + restartBounds.size / 2.f);
    restartText.setPosition(restartButton.getPosition());

        std::string currentInput;
    auto updateInputPosition = [&](const std::string& str) {
        inputText.setString(fmt::format("'{}'", str));
        auto bounds = inputText.getLocalBounds();
        inputText.setOrigin(bounds.position + bounds.size / 2.f);
        inputText.setPosition(sf::Vector2f{
            static_cast<float>(videoMode.size.x) / 2.f,
            static_cast<float>(videoMode.size.y - 60.f)
        });
    };

    updateInputPosition("");

    auto inputTop = inputText.getGlobalBounds().position.y;
    auto wordSpawnLimit = inputTop - inputBufferZone;

    std::uniform_real_distribution<float> yDist(scoreAreaHeight + padding, wordSpawnLimit);
    constexpr float baseWordSpeed = 100.f;
    float wordSpeedMultiplier = 1.f;
    std::uniform_int_distribution<std::size_t> wordDist(0, wordList.size() - 1);

    sf::Clock clock;
    sf::Clock resumeDelayClock;

    sf::RectangleShape playButton({300.f, 80.f});
    playButton.setFillColor(sf::Color{0, 180, 0});
    playButton.setOrigin(playButton.getSize() / 2.f);
    playButton.setPosition({static_cast<float>(videoMode.size.x) / 2.f, 300.f});

    sf::Text playText(*activefont, "PLAY", 36);
    playText.setFillColor(sf::Color::White);
    auto playBounds = playText.getLocalBounds();
    playText.setOrigin(playBounds.position + playBounds.size / 2.f);
    playText.setPosition(playButton.getPosition());

    sf::RectangleShape settingsButton({300.f, 80.f});
    settingsButton.setFillColor(sf::Color{100, 100, 255});
    settingsButton.setOrigin(settingsButton.getSize() / 2.f);
    settingsButton.setPosition({static_cast<float>(videoMode.size.x) / 2.f, 420.f});

    sf::Text settingsText(*activefont, "SETTINGS", 36);
    settingsText.setFillColor(sf::Color::White);
    auto settingsBounds = settingsText.getLocalBounds();
    settingsText.setOrigin(settingsBounds.position + settingsBounds.size / 2.f);
    settingsText.setPosition(settingsButton.getPosition());

    float spawnTimer = 0.f;
    int score = 0;
    int missedCount = 0;
    bool paused = false;
    bool resuming = false;
    bool gameOver = false;
    unsigned int textSize = 36;


    sf::Text pauseText(*activefont, "PAUSED", 64);
    pauseText.setFillColor(sf::Color::Red);
    auto bounds = pauseText.getLocalBounds();
    pauseText.setOrigin(bounds.position + bounds.size / 2.f);
    pauseText.setPosition(sf::Vector2f{
        static_cast<float>(videoMode.size.x) / 2.f,
        static_cast<float>(videoMode.size.y) / 2.f
    });

    sf::Text countdownText(*activefont, "", 96);
    countdownText.setFillColor(sf::Color::Red);
    countdownText.setStyle(sf::Text::Bold);
    countdownText.setPosition(sf::Vector2f{
        static_cast<float>(videoMode.size.x) / 2.f,
        static_cast<float>(videoMode.size.y) / 2.f
    });
    countdownText.setOrigin(countdownText.getLocalBounds().position + countdownText.getLocalBounds().size / 2.f);

    while (window.isOpen()) {
        if (appState == AppState::Menu) {
            window.clear(sf::Color::Black);
            window.draw(playButton);
            window.draw(playText);
            window.draw(settingsButton);
            window.draw(settingsText);
            window.display();

            while (auto const event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) window.close();
                if (auto const key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Up) {
                        if (textSize < 100) textSize += 2;
                    }
                    else if (key->code == sf::Keyboard::Key::Down) {
                        if (textSize > 12) textSize -= 2;
                    }
                    scoreText.setCharacterSize(textSize);
                    livesText.setCharacterSize(textSize);
                    inputText.setCharacterSize(textSize);
                    pauseText.setCharacterSize(textSize);
                    countdownText.setCharacterSize(textSize);
                    gameOverText.setCharacterSize(textSize + 28);
                    bestScoresLabel.setCharacterSize(textSize + 4);
                    restartText.setCharacterSize(textSize - 8);
                    playText.setCharacterSize(textSize);
                    settingsText.setCharacterSize(textSize);

                    for (auto& word : words)
                        word.drawable.setCharacterSize(textSize);

                    updateInputPosition(currentInput);
                    if (key->code == sf::Keyboard::Key::F1) activefont = &font1;
                    else if (key->code == sf::Keyboard::Key::F2) activefont = &font2;
                    else if (key->code == sf::Keyboard::Key::F3) activefont = &font3;

                    if (key->code == sf::Keyboard::Key::Num1) wordSpeedMultiplier = 0.5f;
                    else if (key->code == sf::Keyboard::Key::Num2) wordSpeedMultiplier = 1.0f;
                    else if (key->code == sf::Keyboard::Key::Num3) wordSpeedMultiplier = 1.5f;
                    else if (key->code == sf::Keyboard::Key::Num4) wordSpeedMultiplier = 2.0f;
                    else if (key->code == sf::Keyboard::Key::Num5) wordSpeedMultiplier = 2.5f;

                    if (key->code == sf::Keyboard::Key::Escape) {
                        window.close();
                    }
                }

                if (auto const mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouse->button == sf::Mouse::Button::Left) {
                        auto pos = sf::Vector2f(sf::Mouse::getPosition(window));
                        if (playButton.getGlobalBounds().contains(pos)) {
                            score = 0;
                            missedCount = 0;
                            words.clear();
                            currentInput.clear();
                            updateInputPosition("");
                            scoreText.setString("Score: 0");
                            highScoreTexts.clear();
                            gameOver = false;
                            paused = false;
                            resuming = false;
                            appState = AppState::Game;
                        } else if (settingsButton.getGlobalBounds().contains(pos)) {
                            appState = AppState::Settings;
                        }
                    }
                }
            }
            continue;
        } else if (appState == AppState::Settings) {
            window.clear(sf::Color::Black);
            sf::Text hotkeys(*activefont,
    "HOTKEYS:\n"
    "Pause - Space\n"
    "Exit - Escape\n"
    "Changing speed - from 1 to 5\n"
    "Changing font - from F1 to F3\n"
    "Changing size - arrow up and arrow down",
    36
);

            hotkeys.setFillColor(sf::Color::White);
            auto bounds = hotkeys.getLocalBounds();
            hotkeys.setOrigin(sf::Vector2f{bounds.size.x / 2.f, bounds.size.y / 2.f});
            hotkeys.setPosition(sf::Vector2f{
                static_cast<float>(videoMode.size.x) / 2.f,
                200.f
            });


            window.draw(hotkeys);


            window.display();

            while (auto const event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) window.close();
                if (auto const key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape) appState = AppState::Menu;
                }
            }
            continue;
        }
        while (auto const event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            if (auto const key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Space && !gameOver) {
                    paused = !paused;
                    if (!paused) {
                        resuming = true;
                        resumeDelayClock.restart();
                    }
                }
                if (key->code == sf::Keyboard::Key::Escape) {
                    if (appState == AppState::Menu) {
                        window.close();
                    } else {
                        appState = AppState::Menu;
                    }
                }

            }

            if (!paused && !resuming && !gameOver) {
                if (auto const text = event->getIf<sf::Event::TextEntered>()) {
                    char typed = static_cast<char>(text->unicode);
                    if (typed == '' && !currentInput.empty()) {
                        currentInput.pop_back();
                    }
                    else if (typed >= 33 && typed < 127) {
                        currentInput += typed;
                    }

                    updateInputPosition(currentInput);

                    auto it = std::ranges::find_if(words, [&](const Word& w) {
                        return w.text == currentInput;
                    });

                    if (it != words.end()) {
                        int len = static_cast<int>(currentInput.size());
                        score += (len <= 3) ? 5 : (len <= 7) ? 10 : (len <= 14) ? 20 : 50;
                        scoreText.setString(fmt::format("Score: {}", score));
                        currentInput.clear();
                        updateInputPosition("");
                        words.erase(it);
                    }
                }
            }

            if (gameOver) {
                if (auto const mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouse->button == sf::Mouse::Button::Left) {
                        auto mousePos = sf::Vector2f(sf::Mouse::getPosition(window));
                        if (restartButton.getGlobalBounds().contains(mousePos)) {
                            score = 0;
                            missedCount = 0;
                            words.clear();
                            currentInput.clear();
                            updateInputPosition("");
                            scoreText.setString("Score: 0");
                            highScoreTexts.clear();
                            gameOver = false;
                        }
                    }
                }
            }
        }

        if (resuming) {
            float time = resumeDelayClock.getElapsedTime().asSeconds();
            if (time >= 3.f) {
                resuming = false;
            } else {
                int count = 3 - static_cast<int>(time);
                countdownText.setString(fmt::format("{}", count));
                auto bounds = countdownText.getLocalBounds();
                countdownText.setOrigin(bounds.position + bounds.size / 2.f);
            }
        }

        float dt = clock.restart().asSeconds();

        if (!paused && !resuming && !gameOver) {
            spawnTimer += dt;

            if (spawnTimer > 2.f) {
                const std::string& word = wordList[wordDist(rng)];
                float y = yDist(rng);
                float speed = baseWordSpeed * wordSpeedMultiplier;
                words.emplace_back(word, *activefont, y, speed, sf::Color::White, textSize);


                spawnTimer = 0.f;
            }

            for (auto& word : words) {
                float y = word.drawable.getPosition().y;
                if (y < inputTop - padding) {
                    word.update(dt);
                }
            }

            auto before = words.size();
            words.erase(std::remove_if(words.begin(), words.end(), [&](const Word& w) {
                return w.rightEdge() > screenWidth;
            }), words.end());

            int missedNow = static_cast<int>(before - words.size());
            missedCount += missedNow;

            if (missedCount >= 5) {
                gameOver = true;
                saveScore("assets/scores.txt", score);
                auto topScores = loadHighScores("assets/scores.txt");
                highScoreTexts.clear();
                for (std::size_t i = 0; i < topScores.size(); ++i) {
                    sf::Text line(*activefont, fmt::format("{}. {}", i + 1, topScores[i]), 28);
                    line.setFillColor(sf::Color{255, 215, 0});
                    line.setPosition(sf::Vector2f{
                        static_cast<float>(videoMode.size.x) / 2.f,
                        270.f + static_cast<float>(i) * 70.f
                    });
auto bounds = line.getGlobalBounds();
                    line.setOrigin(sf::Vector2f{bounds.size.x * 0.5f, 0.f});

                    highScoreTexts.push_back(line);
                }
            }

            std::string lives;
            for (int i = 0; i < 5; ++i) {
                lives += (i < (5 - missedCount)) ? "x" : ".";
            }
            livesText.setString(lives);

            auto livesBounds = livesText.getLocalBounds();
            livesText.setOrigin(livesBounds.position);
            livesText.setPosition(sf::Vector2f{
                static_cast<float>(videoMode.size.x) - livesBounds.size.x - 20.f,
                10.f
            });
        }

        window.clear(sf::Color::Black);

        if (!gameOver) {
            window.draw(scoreText);
            window.draw(livesText);
            window.draw(inputText);

            for (const auto& word : words) {
                if (word.text.starts_with(currentInput) && !currentInput.empty()) {
                    sf::Text typed(word.drawable);
                    typed.setString(currentInput);
                    typed.setFillColor(sf::Color::Green);

                    sf::Text rest(word.drawable);
                    rest.setString(word.text.substr(currentInput.size()));

                    float offsetX = typed.findCharacterPos(currentInput.size()).x - typed.getPosition().x;

                    rest.setPosition(sf::Vector2f{
                        word.drawable.getPosition().x + offsetX,
                        word.drawable.getPosition().y
                    });
                    rest.setFillColor(sf::Color::White);

                    window.draw(typed);
                    window.draw(rest);
                } else {
                    window.draw(word.drawable);
                }
            }

            if (paused) window.draw(pauseText);
            if (resuming) window.draw(countdownText);
        } else {
            window.draw(gameOverText);
            window.draw(bestScoresLabel);
            for (auto& t : highScoreTexts) {
                window.draw(t);
            }
            window.draw(restartButton);
            window.draw(restartText);
        }

        window.display();
    }

    return 0;
}
