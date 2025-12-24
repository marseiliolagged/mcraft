#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <optional>

enum class BlockType {
    Grass = 0,
    Dirt  = 1,
    Stone = 2
};

struct Tile {
    BlockType type;
    sf::Sprite sprite;

    Tile(BlockType t,
         const sf::Texture& texture,
         const sf::IntRect& uv)
        : type(t), sprite(texture, uv) {}
};

class Game {
public:
    Game();
    void run();

private:
    void processEvents();
    void update(float dt);
    void render();
    void loadChunk(int chunkX);

private:
    sf::RenderWindow window;
    sf::Clock clock;
    sf::View camera;

    static constexpr float SCREEN_WIDTH  = 1280.f;
    static constexpr float SCREEN_HEIGHT = 720.f;
    static constexpr float TILE_SIZE     = 32.f;
    static constexpr float BREAK_TIME    = 2.0f;
    static constexpr float MINING_RANGE  = 96.f;

    static constexpr int CHUNK_WIDTH  = 40;
    static constexpr int CHUNK_HEIGHT = 25;

    int currentChunkX;

    // Player
    sf::RectangleShape player;
    sf::Vector2f velocity;
    float playerSpeed;
    float gravity;
    bool onGround;

    // World
    sf::Texture tileset;
    std::vector<Tile> tiles;

    // Mining
    std::optional<sf::Vector2f> miningTilePos;
    float miningTimer;
};
