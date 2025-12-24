#include "Game/Game.hpp"
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <iostream>
#include <cmath>

Game::Game()
    : window(sf::VideoMode({ 1280, 720 }), "mcraft"),
    currentChunkX(0),
    playerSpeed(300.f),
    gravity(2000.f),
    onGround(false),
    miningTimer(0.f)
{
    window.setFramerateLimit(144);
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    bool loaded =
        tileset.loadFromFile("assets/tiles/tileset.png") ||
        tileset.loadFromFile("../assets/tiles/tileset.png") ||
        tileset.loadFromFile("../../assets/tiles/tileset.png");

    if (!loaded)
    {
        std::cerr << "ERROR: tileset.png not found\n";
        std::exit(1);
    }

    player.setSize({ 32.f, 48.f });
    player.setFillColor(sf::Color::Green);
    player.setOrigin(player.getSize() / 2.f);
    player.setPosition({ SCREEN_WIDTH / 2.f, 0.f });
    velocity = { 0.f, 0.f };

    camera.setSize({ SCREEN_WIDTH, SCREEN_HEIGHT });
    camera.setCenter({ SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f });

    loadChunk(0);
}

void Game::loadChunk(int)
{
    tiles.clear();
    miningTilePos.reset();
    miningTimer = 0.f;

    int surface = 10 + std::rand() % 5;

    for (int x = 0; x < CHUNK_WIDTH; ++x)
    {
        if (std::rand() % 3 == 0)
            surface += (std::rand() % 3) - 1;

        surface = std::clamp(surface, 6, 14);

        for (int y = surface; y < CHUNK_HEIGHT; ++y)
        {
            bool cave = (y > surface + 2) && (std::rand() % 100 < 12);
            if (cave) continue;

            BlockType type =
                (y == surface) ? BlockType::Grass :
                (y < surface + 4) ? BlockType::Dirt :
                BlockType::Stone;

            int id = static_cast<int>(type);

            sf::IntRect uv(
                sf::Vector2i{ id * 32, 0 },
                sf::Vector2i{ 32, 32 }
            );

            Tile tile(type, tileset, uv);
            tile.sprite.setPosition({ x * 32.f, y * 32.f });
            tiles.push_back(tile);
        }
    }
}

void Game::run()
{
    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        processEvents();
        update(dt);
        render();
    }
}

void Game::processEvents()
{
    while (auto e = window.pollEvent())
    {
        if (e->is<sf::Event::Closed>())
            window.close();
    }
}

void Game::update(float dt)
{
    // ===== INPUT =====
    velocity.x = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
        velocity.x = -playerSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
        velocity.x = playerSpeed;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && onGround)
    {
        velocity.y = -750.f;
        onGround = false;
    }

    velocity.y += gravity * dt;

    // ===== MOVE X =====
    player.move({ velocity.x * dt, 0.f });

    sf::FloatRect pBounds = player.getGlobalBounds();

    for (auto& tile : tiles)
    {
        sf::FloatRect tBounds = tile.sprite.getGlobalBounds();
        auto overlap = pBounds.findIntersection(tBounds);
        if (!overlap) continue;

        // Horizontal resolution
        if (overlap->size.x < overlap->size.y)
        {
            if (velocity.x > 0.f)
            {
                // moving right
                player.setPosition({
                    tBounds.position.x - player.getSize().x / 2.f,
                    player.getPosition().y
                    });
            }
            else if (velocity.x < 0.f)
            {
                // moving left
                player.setPosition({
                    tBounds.position.x + tBounds.size.x + player.getSize().x / 2.f,
                    player.getPosition().y
                    });
            }

            velocity.x = 0.f;
            pBounds = player.getGlobalBounds();
        }
    }

    // ===== MOVE Y =====
    player.move({ 0.f, velocity.y * dt });
    onGround = false;

    pBounds = player.getGlobalBounds();

    for (auto& tile : tiles)
    {
        sf::FloatRect tBounds = tile.sprite.getGlobalBounds();
        auto overlap = pBounds.findIntersection(tBounds);
        if (!overlap) continue;

        // Vertical resolution
        if (overlap->size.y < overlap->size.x)
        {
            if (velocity.y > 0.f)
            {
                // falling
                player.setPosition({
                    player.getPosition().x,
                    tBounds.position.y - player.getSize().y / 2.f
                    });
                velocity.y = 0.f;
                onGround = true;
            }
            else if (velocity.y < 0.f)
            {
                // jumping up
                player.setPosition({
                    player.getPosition().x,
                    tBounds.position.y + tBounds.size.y + player.getSize().y / 2.f
                    });
                velocity.y = 0.f;
            }

            pBounds = player.getGlobalBounds();
        }
    }

    // ===== MINING =====
    if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left))
    {
        sf::Vector2f mouseWorld =
            window.mapPixelToCoords(
                sf::Mouse::getPosition(window),
                camera
            );

        sf::Vector2f pc = player.getPosition();
        float dist = std::hypot(mouseWorld.x - pc.x,
            mouseWorld.y - pc.y);

        if (dist <= MINING_RANGE)
        {
            bool found = false;

            for (auto& tile : tiles)
            {
                if (tile.sprite.getGlobalBounds().contains(mouseWorld))
                {
                    sf::Vector2f pos = tile.sprite.getPosition();

                    if (!miningTilePos || *miningTilePos != pos)
                    {
                        miningTilePos = pos;
                        miningTimer = 0.f;
                    }

                    miningTimer += dt;

                    if (miningTimer >= BREAK_TIME)
                    {
                        tiles.erase(
                            std::remove_if(
                                tiles.begin(),
                                tiles.end(),
                                [&](const Tile& t) {
                                    return t.sprite.getPosition() == pos;
                                }
                            ),
                            tiles.end()
                        );

                        miningTilePos.reset();
                        miningTimer = 0.f;
                    }

                    found = true;
                    break;
                }
            }

            if (!found)
            {
                miningTilePos.reset();
                miningTimer = 0.f;
            }
        }
        else
        {
            miningTilePos.reset();
            miningTimer = 0.f;
        }
    }
    else
    {
        miningTilePos.reset();
        miningTimer = 0.f;
    }

    // ===== HORIZONTAL CHUNK ONLY =====
    if (player.getPosition().x > SCREEN_WIDTH)
    {
        player.setPosition({ 0.f, player.getPosition().y });
        loadChunk(++currentChunkX);
    }
    else if (player.getPosition().x < 0.f)
    {
        player.setPosition({ SCREEN_WIDTH, player.getPosition().y });
        loadChunk(--currentChunkX);
    }
}

void Game::render()
{
    window.clear({ 135, 206, 235 });
    window.setView(camera);

    for (auto& tile : tiles)
        window.draw(tile.sprite);

    if (miningTilePos)
    {
        float progress = std::clamp(miningTimer / BREAK_TIME, 0.f, 1.f);
        sf::RectangleShape overlay({ 32.f * progress, 32.f });
        overlay.setFillColor({ 255, 255, 255, 120 });
        overlay.setPosition(*miningTilePos);
        window.draw(overlay);
    }

    window.draw(player);
    window.display();
}
