

// Requires SFML 3.x

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <sstream>
#include <ctime>
#include <memory>

struct ScoreEntry { std::string name; int score; };
static std::string LEADERBOARD_FILE = "leaderboard.txt";

// Read leaderboard file
std::vector<ScoreEntry> readLeaderboard() {
    std::vector<ScoreEntry> list;
    std::ifstream file(LEADERBOARD_FILE);
    if (!file.is_open()) return list;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        size_t comma = line.rfind(',');
        if (comma == std::string::npos) continue;
        std::string name = line.substr(0, comma);
        int score = std::stoi(line.substr(comma + 1));
        list.push_back({name, score});
    }

    std::sort(list.begin(), list.end(),
              [](auto &a, auto &b){ return a.score > b.score; });

    if (list.size() > 10) list.resize(10);
    return list;
}

// Save score
void appendScore(const std::string &name, int score) {
    std::ofstream file(LEADERBOARD_FILE, std::ios::app);
    if (!file.is_open()) return;
    file << name << "," << score << "\n";
}

float clampf(float v, float mn, float mx) {
    return (v < mn ? mn : (v > mx ? mx : v));
}

bool intersects(const sf::FloatRect& a, const sf::FloatRect& b) {
    return a.findIntersection(b).has_value();
}

int main() {
    const int WIDTH = 800;
    const int HEIGHT = 600;

    sf::VideoMode mode;
    mode.size = { WIDTH, HEIGHT };
    mode.bitsPerPixel = 32;

    sf::RenderWindow window(mode, "Space Shooter", sf::State::Windowed);
    window.setVerticalSyncEnabled(true);

    // Fonts
    sf::Font font;
    bool fontLoaded = font.openFromFile("PressStart2P.ttf");
    if (!fontLoaded) {
        fontLoaded = font.openFromFile("arial.ttf");
        if (!fontLoaded) {
            std::cout << "Warning: Font not found. Using default.\n";
        }
    }

    // Optional sounds
    sf::SoundBuffer shootBuf, hitBuf, overBuf;
    std::unique_ptr<sf::Sound> shootSnd, hitSnd, overSnd;
    bool soundShoot = false, soundHit = false, soundOver = false;
    if (shootBuf.loadFromFile("shoot.wav")) {
        shootSnd = std::make_unique<sf::Sound>(shootBuf);
        soundShoot = true;
    }
    if (hitBuf.loadFromFile("hit.wav")) {
        hitSnd = std::make_unique<sf::Sound>(hitBuf);
        soundHit = true;
    }
    if (overBuf.loadFromFile("gameover.wav")) {
        overSnd = std::make_unique<sf::Sound>(overBuf);
        soundOver = true;
    }

    // Player
    sf::RectangleShape player({40.f, 20.f});
    player.setFillColor(sf::Color::White);
    sf::Vector2f playerPos(WIDTH/2 - 20.f, HEIGHT - 80.f);
    float playerSpeed = 320.f;

    // Bullets
    struct Bullet { sf::RectangleShape rect; sf::Vector2f pos; };
    std::vector<Bullet> bullets;
    float bulletSpeed = 700.f;
    int shootCooldown = 0;

    // Enemies
    struct Enemy { sf::RectangleShape rect; sf::Vector2f pos; float phase; };
    std::vector<Enemy> enemies;
    std::vector<int> explodeTimer;
    float enemySpeed = 80.f;
    int spawnTimer = 0;

    std::mt19937 rng((unsigned)time(nullptr));
    std::uniform_real_distribution<float> distX(20, WIDTH - 50);

    // Stars (background)
    struct Star { sf::Vector2f pos; float speed; float size; };
    std::vector<Star> stars;
    stars.reserve(150);
    for (int i = 0; i < 150; ++i) {
        stars.push_back({ {(float)(rng() % WIDTH), (float)(rng() % HEIGHT)}, 
                          float(30 + (rng()%70)), 
                          float(1 + (rng()%2)) });
    }

    // Game state
    enum GameState { MENU, PLAYING, GAME_OVER, LEADERBOARD };
    GameState state = MENU;
    int score = 0;
    bool enteringName = false;
    std::string nameInput;

    sf::Clock clock;
    float pulse = 0.f;
    float menuPulse = 0.f;

    // Main loop
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        pulse += dt * 4.f;
        menuPulse += dt * 2.f;

        // Event processing
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            // MENU input
            if (state == MENU) {
                if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                        score = 0;
                        bullets.clear();
                        enemies.clear();
                        explodeTimer.clear();
                        playerPos = {WIDTH/2 - 20.f, HEIGHT - 80.f};
                        spawnTimer = 0;
                        state = PLAYING;
                    } else if (key->code == sf::Keyboard::Key::L) {
                        state = LEADERBOARD;
                    } else if (key->code == sf::Keyboard::Key::Escape) {
                        window.close();
                    }
                }
            }
            // LEADERBOARD input
            else if (state == LEADERBOARD) {
                if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape || 
                        key->code == sf::Keyboard::Key::Enter) {
                        state = MENU;
                    }
                }
            }
            // GAME_OVER name entry
            else if (state == GAME_OVER && enteringName) {
                if (auto* txt = event->getIf<sf::Event::TextEntered>()) {
                    uint32_t ch = txt->unicode;
                    if (ch == 8) { // backspace
                        if (!nameInput.empty()) nameInput.pop_back();
                    } else if (ch == 13) { // Enter
                        if (nameInput.empty()) nameInput = "Player";
                        appendScore(nameInput, score);
                        nameInput.clear();
                        enteringName = false;
                        state = LEADERBOARD;
                    } else if (ch >= 32 && ch < 127 && nameInput.size() < 12) {
                        nameInput.push_back(static_cast<char>(ch));
                    }
                }
            }
            // PLAYING input (shoot)
            else if (state == PLAYING) {
                if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
                        if (shootCooldown <= 0) {
                            Bullet b;
                            b.rect = sf::RectangleShape({4.f, 12.f});
                            b.rect.setFillColor(sf::Color::Cyan);
                            b.pos = {playerPos.x + 18.f, playerPos.y - 10.f};
                            b.rect.setPosition(b.pos);
                            bullets.push_back(b);
                            shootCooldown = 10;
                            if (soundShoot && shootSnd) shootSnd->play();
                        }
                    } else if (key->code == sf::Keyboard::Key::Escape) {
                        state = MENU;
                    }
                }
            }
        }

        // Update based on state
        if (state == PLAYING) {
            // Background stars
            for (auto &s : stars) {
                s.pos.y += s.speed * dt;
                if (s.pos.y > HEIGHT) {
                    s.pos.y = -2.f;
                    s.pos.x = float(rng() % WIDTH);
                }
            }

            // Player movement
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
                playerPos.x -= playerSpeed * dt;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || 
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
                playerPos.x += playerSpeed * dt;
            playerPos.x = clampf(playerPos.x, 10.f, WIDTH - 50.f);
            player.setPosition(playerPos);

            // Player pulse effect
            int pulseOffset = int(std::sin(pulse) * 40.f);
            player.setFillColor(sf::Color(100, 200 + pulseOffset, 255));

            // Bullets update
            if (shootCooldown > 0) shootCooldown--;
            for (int i = int(bullets.size()) - 1; i >= 0; --i) {
                bullets[i].pos.y -= bulletSpeed * dt;
                bullets[i].rect.setPosition(bullets[i].pos);
                if (bullets[i].pos.y < -10.f) bullets.erase(bullets.begin() + i);
            }

            // Spawn enemies
            spawnTimer--;
            int spawnInterval = std::max(20, 90 - score/5);
            if (spawnTimer <= 0) {
                spawnTimer = spawnInterval;
                Enemy e;
                e.rect = sf::RectangleShape({30.f, 20.f});
                e.rect.setFillColor(sf::Color::Red);
                e.pos = { distX(rng), -30.f };
                e.phase = float(rng() % 100) / 100.f * 6.28f;
                e.rect.setPosition(e.pos);
                enemies.push_back(e);
                explodeTimer.push_back(0);
            }

            // Enemies update
            for (int i = int(enemies.size()) - 1; i >= 0; --i) {
                if (explodeTimer[i] > 0) {
                    explodeTimer[i]--;
                    // Flash white while exploding
                    int alpha = explodeTimer[i] * 40;
                    enemies[i].rect.setFillColor(sf::Color(255, 255, 255, alpha));
                    enemies[i].rect.setPosition({ 
                        enemies[i].pos.x + ((explodeTimer[i] % 2) ? 2.f : -2.f), 
                        enemies[i].pos.y 
                    });
                    if (explodeTimer[i] == 0) {
                        enemies.erase(enemies.begin() + i);
                        explodeTimer.erase(explodeTimer.begin() + i);
                    }
                    continue;
                }

                // Normal movement
                enemies[i].pos.y += (enemySpeed + score/8.f) * dt;
                enemies[i].pos.x += std::sin(enemies[i].pos.y * 0.04f + enemies[i].phase) * 30.f * dt;
                enemies[i].rect.setPosition(enemies[i].pos);

                // Check if enemy reached bottom
                if (enemies[i].pos.y > HEIGHT) {
                    state = GAME_OVER;
                    enteringName = true;
                    if (soundOver && overSnd) overSnd->play();
                    break;
                }

                // Check collision with player
                if (intersects(enemies[i].rect.getGlobalBounds(), player.getGlobalBounds())) {
                    state = GAME_OVER;
                    enteringName = true;
                    if (soundOver && overSnd) overSnd->play();
                    break;
                }
            }

            // Bullet hits
            for (int j = int(bullets.size()) - 1; j >= 0 && state == PLAYING; --j) {
                for (int i = int(enemies.size()) - 1; i >= 0; --i) {
                    if (explodeTimer[i] == 0 && 
                        intersects(enemies[i].rect.getGlobalBounds(), bullets[j].rect.getGlobalBounds())) {
                        explodeTimer[i] = 8;
                        bullets.erase(bullets.begin() + j);
                        score += 10;
                        if (soundHit && hitSnd) hitSnd->play();
                        goto next_bullet;
                    }
                }
                next_bullet: ;
            }
        }

        // ============= DRAWING =============
        window.clear(sf::Color(5, 5, 20)); 

      
        for (auto &s : stars) {
            sf::RectangleShape starDot({s.size, s.size});
            starDot.setPosition(s.pos);
            int brightness = 150 + int(std::sin(s.pos.y * 0.1f) * 80);
            starDot.setFillColor(sf::Color(brightness, brightness, brightness + 50));
            window.draw(starDot);
        }

            // MENU STATE
        if (state == MENU) {
            // Title with glow effect
            sf::Text title(font, "SPACE SHOOTER", 42);
            title.setPosition({WIDTH/2 - 240.f, 100.f});
            int titlePulse = int(std::sin(menuPulse) * 30 + 225);
            title.setFillColor(sf::Color(0, titlePulse, 255));
            window.draw(title);

            // Subtitle
            sf::Text subtitle(font, "Defend Earth from Invaders!", 16);
            subtitle.setPosition({WIDTH/2 - 180.f, 160.f});
            subtitle.setFillColor(sf::Color(150, 200, 255));
            window.draw(subtitle);

            // Menu options
            sf::Text startText(font, "Press SPACE to Start", 20);
            startText.setPosition({WIDTH/2 - 150.f, 280.f});
            int startAlpha = int(std::sin(menuPulse * 2) * 55 + 200);
            startText.setFillColor(sf::Color(0, 255, 100, startAlpha));
            window.draw(startText);

            sf::Text lbText(font, "Press L for Leaderboard", 16);
            lbText.setPosition({WIDTH/2 - 140.f, 330.f});
            lbText.setFillColor(sf::Color(200, 200, 200));
            window.draw(lbText);

            sf::Text exitText(font, "Press ESC to Exit", 16);
            exitText.setPosition({WIDTH/2 - 110.f, 360.f});
            exitText.setFillColor(sf::Color(200, 200, 200));
            window.draw(exitText);

            // Controls info
            sf::Text controls(font, "Controls:", 14);
            controls.setPosition({WIDTH/2 - 60.f, 440.f});
            controls.setFillColor(sf::Color(255, 200, 100));
            window.draw(controls);

            sf::Text controlInfo(font, "Arrow Keys / A-D : Move\nSPACE : Shoot", 12);
            controlInfo.setPosition({WIDTH/2 - 90.f, 465.f});
            controlInfo.setFillColor(sf::Color(180, 180, 180));
            window.draw(controlInfo);

            window.display();
            continue;
        }

        // LEADERBOARD STATE 
        if (state == LEADERBOARD) {
            // Title
            sf::Text lbTitle(font, "LEADERBOARD", 36);
            lbTitle.setPosition({WIDTH/2 - 180.f, 60.f});
            lbTitle.setFillColor(sf::Color(255, 215, 0));
            window.draw(lbTitle);

            // Display scores
            auto topScores = readLeaderboard();
            float yPos = 140.f;
            
            for (size_t i = 0; i < topScores.size() && i < 10; ++i) {
                sf::Text entry(font, "", 16);
                std::string rank = std::to_string(i + 1);
                if (i == 0) rank += "st";
                else if (i == 1) rank += "nd";
                else if (i == 2) rank += "rd";
                else rank += "th";
                
                entry.setString(rank + ".  " + topScores[i].name + 
                               std::string(15 - topScores[i].name.length(), ' ') + 
                               std::to_string(topScores[i].score));
                entry.setPosition({WIDTH/2 - 180.f, yPos});
                
                if (i < 3) {
                    // Gold, silver, bronze
                    if (i == 0) entry.setFillColor(sf::Color(255, 215, 0));
                    else if (i == 1) entry.setFillColor(sf::Color(192, 192, 192));
                    else entry.setFillColor(sf::Color(205, 127, 50));
                } else {
                    entry.setFillColor(sf::Color(200, 200, 200));
                }
                
                window.draw(entry);
                yPos += 35.f;
            }

            if (topScores.empty()) {
                sf::Text noScores(font, "No scores yet!", 20);
                noScores.setPosition({WIDTH/2 - 120.f, 250.f});
                noScores.setFillColor(sf::Color(150, 150, 150));
                window.draw(noScores);
            }

            // Back instruction
            sf::Text backText(font, "Press ESC to return", 14);
            backText.setPosition({WIDTH/2 - 120.f, HEIGHT - 60.f});
            backText.setFillColor(sf::Color(100, 200, 255));
            window.draw(backText);

            window.display();
            continue;
        }

        // PLAYING STATE

        // game border
        sf::RectangleShape gameBorder({float(WIDTH - 20), float(HEIGHT - 20)});
        gameBorder.setPosition({10.f, 10.f});
        gameBorder.setFillColor(sf::Color::Transparent);
        gameBorder.setOutlineThickness(3.f);
        gameBorder.setOutlineColor(sf::Color(0, 150, 200, 180));
        window.draw(gameBorder);

        // objects
        window.draw(player);
        for (auto &b : bullets) window.draw(b.rect);
        for (auto &e : enemies) window.draw(e.rect);

        // HUD - Score
        sf::Text scoreText(font, "SCORE: " + std::to_string(score), 16);
        scoreText.setPosition({20.f, 20.f});
        scoreText.setFillColor(sf::Color(0, 255, 150));
        window.draw(scoreText);

        // Controls hint
        sf::Text hint(font, "SPACE: Shoot  ESC: Menu", 10);
        hint.setPosition({WIDTH - 200.f, HEIGHT - 25.f});
        hint.setFillColor(sf::Color(150, 150, 150, 180));
        window.draw(hint);

        //  GAME OVER OVERLAY
        if (state == GAME_OVER) {
            // Dark overlay
            sf::RectangleShape overlay({float(WIDTH), float(HEIGHT)});
            overlay.setFillColor(sf::Color(0, 0, 0, 200));
            window.draw(overlay);

            // Game Over title
            sf::Text overTitle(font, "GAME OVER", 48);
            overTitle.setPosition({WIDTH/2 - 200.f, HEIGHT/2 - 140.f});
            overTitle.setFillColor(sf::Color(255, 50, 50));
            window.draw(overTitle);

            // Final score
            sf::Text finalScore(font, "Score: " + std::to_string(score), 24);
            finalScore.setPosition({WIDTH/2 - 100.f, HEIGHT/2 - 60.f});
            finalScore.setFillColor(sf::Color(255, 215, 0));
            window.draw(finalScore);

            if (enteringName) {
                // Name entry prompt
                sf::Text prompt(font, "Enter your name:", 16);
                prompt.setPosition({WIDTH/2 - 110.f, HEIGHT/2 + 10.f});
                prompt.setFillColor(sf::Color(200, 200, 200));
                window.draw(prompt);

                // Name input box background
                sf::RectangleShape inputBox({300.f, 40.f});
                inputBox.setPosition({WIDTH/2 - 150.f, HEIGHT/2 + 50.f});
                inputBox.setFillColor(sf::Color(40, 40, 60));
                inputBox.setOutlineThickness(2.f);
                inputBox.setOutlineColor(sf::Color(0, 200, 255));
                window.draw(inputBox);

                // Name text
                sf::Text nameTxt(font, nameInput + "_", 20);
                nameTxt.setPosition({WIDTH/2 - 140.f, HEIGHT/2 + 58.f});
                nameTxt.setFillColor(sf::Color(0, 255, 200));
                window.draw(nameTxt);

                // Instructions
                sf::Text instruction(font, "Press ENTER when done", 12);
                instruction.setPosition({WIDTH/2 - 100.f, HEIGHT/2 + 110.f});
                int instrAlpha = int(std::sin(menuPulse * 3) * 55 + 150);
                instruction.setFillColor(sf::Color(150, 150, 150, instrAlpha));
                window.draw(instruction);
            }
        }

        window.display();
    }

    return 0;
}