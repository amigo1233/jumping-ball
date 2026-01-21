#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cmath>
#include <iostream>

static const char* PING_PATH = "assets/ping.wav";

// маленькие векторные хелперы
static float dot(const sf::Vector2f& a, const sf::Vector2f& b) {
    return a.x * b.x + a.y * b.y;
}
static float len(const sf::Vector2f& v) {
    return std::sqrt(dot(v, v));
}
static sf::Vector2f normalize(const sf::Vector2f& v) {
    float l = len(v);
    if (l <= 1e-8f) return {0.f, 0.f};
    return {v.x / l, v.y / l};
}

// HSV -> RGB для перелива цвета
static sf::Color hsvToRgb(float h, float s, float v) {
    h = std::fmod(h, 360.f);
    if (h < 0) h += 360.f;

    float c = v * s;
    float x = c * (1 - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
    float m = v - c;

    float r=0, g=0, b=0;
    if (h < 60)      { r = c; g = x; b = 0; }
    else if (h < 120){ r = x; g = c; b = 0; }
    else if (h < 180){ r = 0; g = c; b = x; }
    else if (h < 240){ r = 0; g = x; b = c; }
    else if (h < 300){ r = x; g = 0; b = c; }
    else             { r = c; g = 0; b = x; }

    auto toByte = [](float t) -> sf::Uint8 {
        int val = (int)std::round(t * 255.f);
        if (val < 0) val = 0;
        if (val > 255) val = 255;
        return (sf::Uint8)val;
    };

    return sf::Color(toByte(r + m), toByte(g + m), toByte(b + m));
}

// Ball
struct Ball {
    float r = 10.f;
    sf::Vector2f pos{0.f, 0.f};
    sf::Vector2f vel{0.f, 0.f};

    // физика
    float gravity = 900.f;        // px/s^2 (подбирай)
    float restitution = 1.0f;    // упругость отскока (1 = идеально)

    // звук
    sf::SoundBuffer pingBuf;
    sf::Sound ping;

    // цвет
    float hue = 0.f;

    bool loadSound() {
        if (!pingBuf.loadFromFile(PING_PATH)) {
            std::cerr << "Failed to load: " << PING_PATH << "\n";
            return false;
        }
        ping.setBuffer(pingBuf);
        ping.setVolume(50.f);
        return true;
    }

    void update(float dt) {
        // гравитация вниз: увеличивает вертикальную скорость
        vel.y += gravity * dt;

        // движение
        pos += vel * dt;

        // перелив цвета
        hue += 120.f * dt; // скорость смены цвета (град/сек)
        if (hue >= 360.f) hue -= 360.f;
    }

    void collideWithCircle(const sf::Vector2f& center, float bigR) {
        // хотим, чтобы мяч НЕ выходил за круг:
        // |pos - center| <= bigR - r
        sf::Vector2f d = pos - center;
        float dist = len(d);
        float maxDist = bigR - r;

        if (dist <= maxDist) return; // всё внутри

        // нормаль (от центра к мячу)
        sf::Vector2f n = (dist > 1e-6f) ? sf::Vector2f(d.x / dist, d.y / dist) : sf::Vector2f(1.f, 0.f);

        // 1) Ставим мяч ровно на границу (это убирает "тряску")
        pos = center + n * maxDist;

        // 2) Отражаем скорость только если мяч летит "в стену"
        float vn = dot(vel, n); // нормальная компонента
        if (vn > 0.f) {
            if (r <= bigR - 2.f ) {
                r += 2.f;
                maxDist = bigR - r;
                pos = center + n * maxDist;
            }
            // отражение: v' = v - 2*(v·n)*n
            vel = vel - (2.f * vn) * n;

            // упругость
            vel *= restitution;
            ping.play();
        }
    }

    void draw(sf::RenderWindow& window) const {
        sf::CircleShape shape(r);
        shape.setOrigin(r, r);
        shape.setPosition(pos);

        // цвет из HSV
        shape.setFillColor(hsvToRgb(hue, 1.f, 1.f));

        window.draw(shape);
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode(800, 600), "Jumping ball in circle (SFML)");
    window.setFramerateLimit(120);

    // Большой круг-арена
    sf::Vector2f center(window.getSize().x * 0.5f, window.getSize().y * 0.5f);
    float arenaR = 220.f;

    sf::CircleShape arena(arenaR);
    arena.setOrigin(arenaR, arenaR);
    arena.setPosition(center);
    arena.setFillColor(sf::Color::White);
    arena.setOutlineThickness(5.f);
    arena.setOutlineColor(sf::Color::Black);

    // Мяч
    Ball ball;
    ball.r = 10.f;
    ball.pos = center + sf::Vector2f(50.f, -50.f);
    ball.vel = sf::Vector2f(120.f, 0.f); // стартовая скорость

    ball.loadSound(); // если не загрузится — просто не будет звука

    sf::Clock clock;

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) window.close();
        }

        float dt = clock.restart().asSeconds();
        // защита от “скачка” dt (например при переносе окна)
        if (dt > 0.03f) dt = 0.03f;

        ball.update(dt);
        ball.collideWithCircle(center, arenaR);

        window.clear(sf::Color(198, 198, 198));
        window.draw(arena);
        ball.draw(window);
        window.display();
    }

    return 0;
}
