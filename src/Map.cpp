#include "Map.h"
#include "ResourceManager.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <filesystem>

namespace {
// Append an axis-aligned filled rectangle (two triangles) to a triangle list.
void appendRect(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f size,
                sf::Color color) {
    const sf::Vector2f tl = pos;
    const sf::Vector2f tr{pos.x + size.x, pos.y};
    const sf::Vector2f br{pos.x + size.x, pos.y + size.y};
    const sf::Vector2f bl{pos.x, pos.y + size.y};
    va.append(sf::Vertex{tl, color});
    va.append(sf::Vertex{tr, color});
    va.append(sf::Vertex{br, color});
    va.append(sf::Vertex{tl, color});
    va.append(sf::Vertex{br, color});
    va.append(sf::Vertex{bl, color});
}

// Append a textured rectangle (two triangles): the full texture is mapped onto
// the tile. `tex` is the texture size in pixels.
void appendTexturedRect(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f size,
                        sf::Vector2f tex) {
    const sf::Color w = sf::Color::White;
    const sf::Vector2f tl = pos;
    const sf::Vector2f tr{pos.x + size.x, pos.y};
    const sf::Vector2f br{pos.x + size.x, pos.y + size.y};
    const sf::Vector2f bl{pos.x, pos.y + size.y};
    va.append(sf::Vertex{tl, w, {0.f, 0.f}});
    va.append(sf::Vertex{tr, w, {tex.x, 0.f}});
    va.append(sf::Vertex{br, w, {tex.x, tex.y}});
    va.append(sf::Vertex{tl, w, {0.f, 0.f}});
    va.append(sf::Vertex{br, w, {tex.x, tex.y}});
    va.append(sf::Vertex{bl, w, {0.f, tex.y}});
}

// Mimic sf::RectangleShape's outward outline: a larger outline-coloured rect
// behind the fill, expanded by `thickness` on every side.
void appendOutlinedRect(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f size,
                        sf::Color fill, sf::Color outline, float thickness) {
    appendRect(va, {pos.x - thickness, pos.y - thickness},
               {size.x + 2.f * thickness, size.y + 2.f * thickness}, outline);
    appendRect(va, pos, size, fill);
}

// Append a filled rectangle rotated about its own center (for the rope twists).
void appendRotatedRect(sf::VertexArray& va, sf::Vector2f center,
                       sf::Vector2f size, float angleDeg, sf::Color color) {
    const float rad = angleDeg * 3.14159265f / 180.f;
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    const sf::Vector2f h = size / 2.f;
    auto rot = [&](float x, float y) {
        return sf::Vertex{{center.x + x * c - y * s, center.y + x * s + y * c},
                          color};
    };
    const sf::Vertex tl = rot(-h.x, -h.y);
    const sf::Vertex tr = rot( h.x, -h.y);
    const sf::Vertex br = rot( h.x,  h.y);
    const sf::Vertex bl = rot(-h.x,  h.y);
    va.append(tl); va.append(tr); va.append(br);
    va.append(tl); va.append(br); va.append(bl);
}
} // namespace

// Minimal fallback level, used ONLY if the real level file cannot be opened
// (e.g. levels/ wasn't copied next to the executable). Kept deliberately tiny
// so it is obviously an emergency placeholder and never mistaken for a real
// level — edit actual levels in levels/*.txt, not here.
static const char* DEFAULT_LEVEL =
    "####################\n"
    "#P.................#\n"
    "#.......o..o.......#\n"
    "#..R...........F...#\n"
    "#....##########....#\n"
    "#..................#\n"
    "#........o.........#\n"
    "####################\n";

void Map::loadFromFile(const std::string& filename) {
    m_grid.clear();
    m_enemySpawns.clear();
    m_coinSpawns.clear();
    m_carrotSpawns.clear();
    m_tntSpawns.clear();
    m_eggSpawns.clear();
    m_pipes.clear();
    m_powerUpSpawns.clear();
    m_crumbles.clear();
    m_hasGoal = false;
    m_hasPrincess = false;

    // Level number from the filename (e.g. "levels/level2.txt" -> 2), used to
    // pick the per-level wall texture. Defaults to 1 if no digit is found.
    m_levelNumber = 1;
    for (char ch : filename) {
        if (ch >= '1' && ch <= '9') { m_levelNumber = ch - '0'; break; }
    }

    // Try to open file; if it fails, use the built-in default level
    std::ifstream fileStream(filename);
    std::istringstream fallbackStream;
    if (!fileStream.is_open()) {
        fallbackStream.str(DEFAULT_LEVEL);
    }
    std::istream& input = fileStream.is_open()
        ? static_cast<std::istream&>(fileStream)
        : static_cast<std::istream&>(fallbackStream);

    std::string line;
    int row = 0;
    while (std::getline(input, line)) {
        // Strip trailing \r (Windows line endings)
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty()) continue;

        std::vector<char> gridRow;
        for (int col = 0; col < static_cast<int>(line.size()); ++col) {
            char c = line[col];
            sf::Vector2f pos(static_cast<float>(col) * m_tileSize.x,
                             static_cast<float>(row) * m_tileSize.y);
            switch (c) {
                case 'P': m_playerSpawn = pos; c = '.'; break;
                case 'R': case 'C': case 'F': case 'K':
                    m_enemySpawns.emplace_back(c, pos); c = '.'; break;
                // Princess rescue target (level 3). Stored separately and left
                // non-solid so she just stands behind the boss.
                case 'N': m_hasPrincess = true; m_princessSpawn = pos; c = '.'; break;
                case 'o': m_coinSpawns.push_back(pos); c = '.'; break;
                case 'r': m_carrotSpawns.push_back(pos); c = '.'; break;
                case 'B': m_tntSpawns.push_back(pos); c = '.'; break;
                case 'E': m_eggSpawns.push_back(pos); c = '.'; break;
                case 'H': case 'M':
                    m_powerUpSpawns.emplace_back(c, pos); c = '.'; break;
                // Level-exit gate. Stored separately and left non-solid ('.')
                // so the player can walk into it.
                case 'G': m_hasGoal = true; m_goalTopLeft = pos; c = '.'; break;
                // Acid pool stays in the grid (queried via isAcidAt) but is
                // non-solid, so the player can step into it and take damage.
                case 'A': break;
                // Crumbling block stays 'X' in the grid (solid until it
                // collapses) and is tracked for its collapse/respawn timer.
                case 'X': m_crumbles.push_back({row, col}); break;
                // Digits mark fast-travel pipe endpoints. They're stored
                // separately (and drawn from m_pipes), leaving '.' in the grid
                // so they're non-solid and the player can step into them.
                case '0': case '1': case '2': case '3': case '4':
                case '5': case '6': case '7': case '8': case '9':
                    m_pipes.push_back({c - '0', pos}); c = '.'; break;
                // 'T', 'L' and 'V' stay in the grid: T acts as a solid bouncy
                // tile, L/V are queried via isLadderAt/isRopeAt for climbing.
                case 'T': case 'L': case 'V': break;
                default: break;
            }
            gridRow.push_back(c);
        }
        m_grid.push_back(std::move(gridRow));
        ++row;
    }

    buildTileGeometry();
}

void Map::draw(sf::RenderWindow& window) const {
    // Shape-drawn tiles (walls, pipes, and any tile whose sprite is missing)
    // were baked into a single triangle list — one draw call, no per-frame
    // allocation. Textured tiles are then stamped on top as sprites.
    if (m_wallTex && m_wallVertices.getVertexCount() > 0) {
        sf::RenderStates states;
        states.texture = m_wallTex;
        window.draw(m_wallVertices, states);
    }
    window.draw(m_tileVertices);
    // Animated acid: stamp the current bubbling frame over each acid tile.
    if (!m_acidFrames.empty() && m_acidFrameIndex < m_acidFrames.size())
        drawTileSprites(window, m_acidFrames[m_acidFrameIndex], m_acidTiles);
    drawTileSprites(window, m_trampolineTex, m_trampolineTiles,
                    Constants::TRAMPOLINE_DRAW_SCALE);
    drawTileSprites(window, m_ladderTex,     m_ladderTiles);
    drawTileSprites(window, m_ropeTex,       m_ropeTiles);
    // Fast-travel pipe endpoints: stamp the black-hole texture, enlarged and
    // centered on each endpoint tile.
    if (m_pipeTex) {
        sf::Sprite sprite(*m_pipeTex);
        sf::Vector2u ts = m_pipeTex->getSize();
        const float w = m_tileSize.x * Constants::PIPE_DRAW_SCALE;
        const float h = m_tileSize.y * Constants::PIPE_DRAW_HEIGHT_SCALE;
        sprite.setScale({w / static_cast<float>(ts.x), h / static_cast<float>(ts.y)});
        for (const auto& pipe : m_pipes) {
            // Center on the tile horizontally; lift it up so the tall portal
            // hovers in the air above the surface instead of sinking into it.
            const float centerX = pipe.topLeft.x + m_tileSize.x / 2.f;
            const float centerY = pipe.topLeft.y + m_tileSize.y / 2.f
                                - Constants::PIPE_FLOAT_LIFT;
            sprite.setPosition({centerX - w / 2.f, centerY - h / 2.f});
            window.draw(sprite);
        }
    }
    drawCrumbles(window);
}

void Map::update(float deltaTime) {
    // Cycle the acid's bubbling frames.
    if (m_acidFrames.size() >= 2) {
        m_acidFrameTimer += deltaTime;
        if (m_acidFrameTimer >= Constants::ACID_FRAME_INTERVAL) {
            m_acidFrameTimer = 0.f;
            m_acidFrameIndex = (m_acidFrameIndex + 1) % m_acidFrames.size();
        }
    }

    for (auto& cr : m_crumbles) {
        if (cr.timer > 0.f) cr.timer -= deltaTime;
        if (cr.triggered && !cr.gone && cr.timer <= 0.f) {
            // Collapse: become non-solid and start the respawn countdown.
            cr.gone = true;
            cr.timer = Constants::CRUMBLE_RESPAWN;
            m_grid[cr.row][cr.col] = '.';
        } else if (cr.gone && cr.timer <= 0.f) {
            // Respawn: solid and intact again.
            cr.gone = false;
            cr.triggered = false;
            m_grid[cr.row][cr.col] = 'X';
        }
    }
}

void Map::drawCrumbles(sf::RenderWindow& window) const {
    for (const auto& cr : m_crumbles) {
        if (cr.gone) continue;
        sf::Vector2f pos{static_cast<float>(cr.col) * m_tileSize.x,
                         static_cast<float>(cr.row) * m_tileSize.y};
        // Shake horizontally once triggered, so the player sees it's about to go.
        if (cr.triggered)
            pos.x += ((static_cast<int>(cr.timer * 60.f) % 2) ? 2.f : -2.f);

        sf::RectangleShape block(m_tileSize);
        block.setPosition(pos);
        block.setFillColor(cr.triggered ? Constants::CRUMBLE_WARN_COLOR
                                        : Constants::CRUMBLE_COLOR);
        block.setOutlineColor(Constants::CRUMBLE_CRACK_COLOR);
        block.setOutlineThickness(1.f);
        window.draw(block);

        // A diagonal crack so it reads as different from a solid wall.
        sf::RectangleShape crack({m_tileSize.x * 0.9f, 3.f});
        crack.setOrigin({m_tileSize.x * 0.45f, 1.5f});
        crack.setPosition({pos.x + m_tileSize.x * 0.5f, pos.y + m_tileSize.y * 0.5f});
        crack.setRotation(sf::degrees(28.f));
        crack.setFillColor(Constants::CRUMBLE_CRACK_COLOR);
        window.draw(crack);
    }
}

void Map::drawTileSprites(sf::RenderWindow& window, const sf::Texture* tex,
                          const std::vector<sf::Vector2f>& tiles,
                          float scale) const {
    if (!tex || tiles.empty()) return;
    sf::Sprite sprite(*tex);
    sf::Vector2u ts = tex->getSize();
    const float w = m_tileSize.x * scale;
    const float h = m_tileSize.y * scale;
    sprite.setScale({w / static_cast<float>(ts.x),
                     h / static_cast<float>(ts.y)});
    // Center the (possibly enlarged) sprite over its tile and keep its bottom
    // on the tile floor, so any overflow grows upward rather than sinking in.
    const float dx = (w - m_tileSize.x) / 2.f;
    const float dy = (h - m_tileSize.y);
    for (const auto& p : tiles) {
        sprite.setPosition({p.x - dx, p.y - dy});
        window.draw(sprite);
    }
}

void Map::buildTileGeometry() {
    m_tileVertices.clear();
    m_wallVertices.clear();
    m_trampolineTiles.clear();
    m_ladderTiles.clear();
    m_ropeTiles.clear();
    m_acidTiles.clear();
    m_acidFrames.clear();
    m_acidFrameIndex = 0;
    m_acidFrameTimer = 0.f;

    // Load the optional tile textures (cached). A missing file leaves the
    // pointer null, so that tile type falls back to the shape drawing below.
    auto& rm = ResourceManager::instance();
    auto tryLoad = [&rm](const std::string& path) -> const sf::Texture* {
        try { return &rm.getTexture(path); } catch (...) { return nullptr; }
    };
    m_wallTex       = tryLoad("resources/textures/world/wall/wall level "
                              + std::to_string(m_levelNumber) + ".png");
    m_trampolineTex = tryLoad("resources/textures/world/trampoline.png");
    m_ladderTex     = tryLoad("resources/textures/world/ladder.png");
    m_ropeTex       = tryLoad("resources/textures/world/rope.png");
    m_pipeTex       = tryLoad("resources/textures/items/powerups/black hole.png");

    // Acid bubbling frames: "acid 1.png", "acid 2.png", ... until one is missing.
    // Existence check first so the expected end-of-sequence probe stays quiet.
    for (int i = 1; i <= 16; ++i) {
        std::string path = "resources/textures/world/acid/acid " + std::to_string(i) + ".png";
        if (!std::filesystem::exists(path)) break;
        const sf::Texture* frame = tryLoad(path);
        if (!frame) break;
        m_acidFrames.push_back(frame);
    }

    for (int row = 0; row < static_cast<int>(m_grid.size()); ++row) {
        for (int col = 0; col < static_cast<int>(m_grid[row].size()); ++col) {
            char c = m_grid[row][col];
            // 'X' (crumbling) is drawn dynamically in drawCrumbles(), not here.
            if (c != '#' && c != 'T' && c != 'L' && c != 'V' && c != 'A') continue;

            sf::Vector2f pos{static_cast<float>(col) * m_tileSize.x,
                             static_cast<float>(row) * m_tileSize.y};

            if (c == '#') {
                if (m_wallTex) {
                    sf::Vector2u ts = m_wallTex->getSize();
                    appendTexturedRect(m_wallVertices, pos, m_tileSize,
                                       {static_cast<float>(ts.x),
                                        static_cast<float>(ts.y)});
                } else {
                    appendOutlinedRect(m_tileVertices, pos, m_tileSize,
                                       sf::Color(139, 90, 43),
                                       sf::Color(100, 65, 30), 1.f);
                }
            } else if (c == 'A') {
                if (!m_acidFrames.empty()) { m_acidTiles.push_back(pos); continue; }
                // Fallback: darker body with a brighter toxic surface band.
                appendRect(m_tileVertices, pos, m_tileSize, Constants::ACID_DARK_COLOR);
                appendRect(m_tileVertices, pos,
                           {m_tileSize.x, m_tileSize.y * 0.28f},
                           Constants::ACID_COLOR);
            } else if (c == 'T') {
                if (m_trampolineTex) { m_trampolineTiles.push_back(pos); continue; }
                // Fallback: red/orange bouncy mat with a darker base
                appendRect(m_tileVertices,
                           {pos.x, pos.y + m_tileSize.y * 0.6f},
                           {m_tileSize.x, m_tileSize.y * 0.4f},
                           sf::Color(120, 30, 30));
                appendOutlinedRect(m_tileVertices, pos,
                                   {m_tileSize.x, m_tileSize.y * 0.6f},
                                   sf::Color(230, 80, 60),
                                   sf::Color(255, 200, 100), 2.f);
            } else if (c == 'L') {
                if (m_ladderTex) { m_ladderTiles.push_back(pos); continue; }
                // Fallback: two brown rails with horizontal rungs
                sf::Color railColor(150, 100, 60);
                float railW = 5.f;
                appendRect(m_tileVertices,
                           {pos.x + m_tileSize.x * 0.25f, pos.y},
                           {railW, m_tileSize.y}, railColor);
                appendRect(m_tileVertices,
                           {pos.x + m_tileSize.x * 0.75f - railW, pos.y},
                           {railW, m_tileSize.y}, railColor);
                // 2 rungs per tile
                for (int i = 0; i < 2; ++i) {
                    appendRect(m_tileVertices,
                               {pos.x + m_tileSize.x * 0.25f,
                                pos.y + m_tileSize.y * (0.25f + 0.5f * i)},
                               {m_tileSize.x * 0.5f, 4.f}, railColor);
                }
            } else if (c == 'V') {
                if (m_ropeTex) { m_ropeTiles.push_back(pos); continue; }
                // Fallback: a single beige cord down the tile center with short
                // diagonal "twist" marks to suggest braided fibres.
                sf::Color ropeColor(205, 175, 120);
                float ropeW = 6.f;
                appendRect(m_tileVertices,
                           {pos.x + m_tileSize.x * 0.5f - ropeW / 2.f, pos.y},
                           {ropeW, m_tileSize.y}, ropeColor);
                // 3 twist marks per tile
                sf::Color twistColor(150, 120, 75);
                for (int i = 0; i < 3; ++i) {
                    appendRotatedRect(m_tileVertices,
                                      {pos.x + m_tileSize.x * 0.5f,
                                       pos.y + m_tileSize.y * (0.18f + 0.33f * i)},
                                      {ropeW + 4.f, 3.f}, 35.f, twistColor);
                }
            }
        }
    }

    // Fast-travel pipes. If the black-hole texture is present it's stamped over
    // each endpoint in draw() instead; otherwise fall back to a green pipe mouth.
    if (!m_pipeTex) {
        for (const auto& pipe : m_pipes) {
            const sf::Vector2f& pos = pipe.topLeft;

            // Body
            appendOutlinedRect(m_tileVertices,
                               {pos.x + m_tileSize.x * 0.15f, pos.y},
                               {m_tileSize.x * 0.7f, m_tileSize.y},
                               Constants::PIPE_COLOR, Constants::PIPE_RIM_COLOR, 2.f);

            // Rim (the lip around the opening)
            appendOutlinedRect(m_tileVertices, pos,
                               {m_tileSize.x, m_tileSize.y * 0.25f},
                               Constants::PIPE_COLOR, Constants::PIPE_RIM_COLOR, 2.f);

            // Dark mouth inside the rim to suggest an opening
            appendRect(m_tileVertices,
                       {pos.x + m_tileSize.x * 0.15f, pos.y + m_tileSize.y * 0.06f},
                       {m_tileSize.x * 0.7f, m_tileSize.y * 0.12f},
                       sf::Color(15, 60, 30));
        }
    }
}

bool Map::isSolid(int row, int col) const {
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return true;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return true;
    char c = m_grid[row][col];
    // 'X' is an intact crumbling block (it becomes '.' once it collapses).
    // 'A' is acid: solid so it sits flush with the floor (the player stands on
    // it at ground level) while still damaging on contact.
    return c == '#' || c == 'X' || c == 'A';
}

bool Map::isSolidAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    return isSolid(row, col);
}

bool Map::isAcidAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return false;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return false;
    return m_grid[row][col] == 'A';
}

bool Map::isCrumbleAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return false;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return false;
    return m_grid[row][col] == 'X';
}

void Map::triggerCrumbleAt(const sf::Vector2f& worldPos) {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    for (auto& cr : m_crumbles) {
        if (cr.row == row && cr.col == col && !cr.triggered && !cr.gone) {
            cr.triggered = true;
            cr.timer = Constants::CRUMBLE_DELAY;
            return;
        }
    }
}

bool Map::isEnemyWalkableAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return true;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return true;
    char c = m_grid[row][col];
    // Only solid ground is walkable for enemies. Ladders ('L') and trampolines
    // ('T') are excluded on purpose: if ladders counted, a patrolling enemy
    // could sink down the (fully-walkable) ladder shaft and get stuck. With them
    // excluded, patrol enemies simply turn at a ladder hole. (Climbing chasers
    // use isClimbableAt + the climb path, so they're unaffected.)
    return c == '#';
}

bool Map::isTrampolineAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return false;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return false;
    return m_grid[row][col] == 'T';
}

bool Map::isLadderAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return false;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return false;
    return m_grid[row][col] == 'L';
}

bool Map::isRopeAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    if (row < 0 || row >= static_cast<int>(m_grid.size())) return false;
    if (col < 0 || col >= static_cast<int>(m_grid[row].size())) return false;
    return m_grid[row][col] == 'V';
}

bool Map::isClimbableAt(const sf::Vector2f& worldPos) const {
    return isLadderAt(worldPos) || isRopeAt(worldPos);
}

bool Map::isPipeAt(const sf::Vector2f& worldPos) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);
    for (const auto& pipe : m_pipes) {
        int pc = static_cast<int>(pipe.topLeft.x / m_tileSize.x);
        int pr = static_cast<int>(pipe.topLeft.y / m_tileSize.y);
        if (pc == col && pr == row) return true;
    }
    return false;
}

bool Map::getPipeDestination(const sf::Vector2f& worldPos,
                             sf::Vector2f& outDestCenter) const {
    int col = static_cast<int>(worldPos.x / m_tileSize.x);
    int row = static_cast<int>(worldPos.y / m_tileSize.y);

    // Which pipe (if any) is the player standing in?
    int hitId = -1;
    for (const auto& pipe : m_pipes) {
        int pc = static_cast<int>(pipe.topLeft.x / m_tileSize.x);
        int pr = static_cast<int>(pipe.topLeft.y / m_tileSize.y);
        if (pc == col && pr == row) { hitId = pipe.id; break; }
    }
    if (hitId < 0) return false;

    // Find the paired endpoint (same id, a different tile) and return its center.
    for (const auto& pipe : m_pipes) {
        int pc = static_cast<int>(pipe.topLeft.x / m_tileSize.x);
        int pr = static_cast<int>(pipe.topLeft.y / m_tileSize.y);
        if (pipe.id == hitId && !(pc == col && pr == row)) {
            outDestCenter = pipe.topLeft + m_tileSize / 2.f;
            return true;
        }
    }
    return false; // an unpaired pipe digit – nothing to warp to
}

bool Map::hasGoal() const { return m_hasGoal; }
sf::Vector2f Map::getGoalTopLeft() const { return m_goalTopLeft; }
sf::FloatRect Map::getGoalBounds() const { return {m_goalTopLeft, m_tileSize}; }

bool Map::hasPrincess() const { return m_hasPrincess; }
sf::Vector2f Map::getPrincessSpawn() const { return m_princessSpawn; }

sf::Vector2f Map::getTileSize() const { return m_tileSize; }

sf::Vector2i Map::getMapSize() const {
    if (m_grid.empty()) return {0, 0};
    return {static_cast<int>(m_grid[0].size()), static_cast<int>(m_grid.size())};
}

sf::Vector2f Map::getPlayerSpawn() const { return m_playerSpawn; }

std::vector<sf::Vector2f> Map::getEnemySpawns(char type) const {
    std::vector<sf::Vector2f> result;
    for (const auto& [t, pos] : m_enemySpawns)
        if (t == type) result.push_back(pos);
    return result;
}

std::vector<sf::Vector2f> Map::getCoinSpawns() const { return m_coinSpawns; }
std::vector<sf::Vector2f> Map::getCarrotSpawns() const { return m_carrotSpawns; }
std::vector<sf::Vector2f> Map::getTNTSpawns() const { return m_tntSpawns; }
std::vector<sf::Vector2f> Map::getEggSpawns() const { return m_eggSpawns; }

std::vector<sf::Vector2f> Map::getPowerUpSpawns(char type) const {
    std::vector<sf::Vector2f> result;
    for (const auto& [t, pos] : m_powerUpSpawns)
        if (t == type) result.push_back(pos);
    return result;
}
