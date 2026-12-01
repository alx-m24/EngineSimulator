#include <SFML/Graphics.hpp>

using Real = float;

struct kg_per_m3 {
    Real value{};
};

class Gas {
    protected:
        kg_per_m3 m_amount{};
        sf::Color m_color{};

    public:
        const bool m_combustible{};

    public:
        Gas() = default;
        Gas(sf::Color color, bool combustible = false) :  m_color(color), m_combustible(combustible) {}

    public:
        kg_per_m3 getAmount() const {
            return m_amount;
        }

        void setAmount(kg_per_m3 amount) {
            m_amount = amount;
        }

        virtual sf::Color getColor() const {
            return m_color;
        }
};

class Oxygen : public Gas {
    public:
        Oxygen() : Gas(sf::Color::Blue) {}
};

class Combustible : public Gas {
    protected:
        Real oxygen_ratio{};

    public:
        Combustible(sf::Color color) : Gas(color, true) {}
};

struct Cell {
    Real mx{}, my{}; // momentum density, kg/(m^2 s)
    Real E{};        // total energy density, J/m^3
    std::vector<std::unique_ptr<Gas>> m_gases{};

    bool wall{};

    sf::Color getColor() const {
        if (wall) return sf::Color::White;
        sf::Color color = sf::Color::Black;

        kg_per_m3 totalVolume{};
        for (const std::unique_ptr<Gas>& g : m_gases) totalVolume.value += g->getAmount().value;

        for (const std::unique_ptr<Gas>& gas : m_gases) {
            uint8_t r = gas->getColor().r;
            uint8_t g = gas->getColor().g;
            uint8_t b = gas->getColor().b;

            Real ratio = gas->getAmount().value / totalVolume.value;

            color += sf::Color(r * ratio, g * ratio, b * ratio);
        }

        return color;
    }
};

class Grid {
    public:
        static constexpr uint32_t W = 128;
        static constexpr uint32_t H = 72;
        static constexpr sf::Vector2u size = { W, H };

    public:
        std::array<Cell, W * H> m_grid{};

    private:
        std::vector<std::uint8_t> m_pixels{};
        sf::Texture m_texture;
        sf::Sprite m_sprite;

    public:
        Grid(float scale) : m_pixels(static_cast<std::size_t>(W) * H * 4), m_texture(size), m_sprite(m_texture) {
            m_sprite.setScale({scale, scale});
        }


    public:
        void drawGrid(sf::RenderTarget& target) {
            assert(m_grid.size() * 4 == m_pixels.size());

            for (std::size_t i = 0; i < m_grid.size(); ++i) {
                m_pixels[4 * i + 0] = m_grid[i].getColor().r;
                m_pixels[4 * i + 1] = m_grid[i].getColor().g;
                m_pixels[4 * i + 2] = m_grid[i].getColor().b;
                m_pixels[4 * i + 3] = 255;
            }

            m_texture.update(m_pixels.data());
            target.draw(m_sprite);
        }
};

int main() {
    sf::RenderWindow window(sf::VideoMode({1280u, 720u}), "Engine Simulator");
    window.setVerticalSyncEnabled(true);

    Grid world{ std::min(static_cast<float>(window.getSize().x) / Grid::W, static_cast<float>(window.getSize().y) /  Grid::H) };
    uint32_t CellNum = Grid::W * Grid::H;
    Real maxOxygen = 10'000'000.0f;
    Real increment = maxOxygen / CellNum;
    Real oxygen_content = 0.0f;
    for (Cell& c : world.m_grid) {
        c.m_gases.emplace_back(std::make_unique<Oxygen>(Oxygen()))->setAmount(kg_per_m3{ oxygen_content });
        c.m_gases.emplace_back(std::make_unique<Gas>(Gas()))->setAmount(kg_per_m3{ maxOxygen - oxygen_content });
        c.wall = false;
        oxygen_content += increment;
    }



    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
            }
        }

        window.clear(sf::Color(30, 30, 40));
    
        world.drawGrid(window);

        window.display();
    }
}
