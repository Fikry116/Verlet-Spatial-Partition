#include <SFML/Graphics.hpp>
#include <iostream>
#include "solver.hpp"
#include "renderer.hpp"
#include "collision_grid.hpp"

int main() {

    float radius = 7.f;
    float cell_size = radius*2.1f;

    sf::RenderWindow window(sf::VideoMode({Utils::width, Utils::height}), "GG" );
    Renderer myRenderer(window);
    CollisionGrid collisionGrid(Utils::width, Utils::height, cell_size);
    Solver mySolver(&collisionGrid);

    sf::Font font;
    if (!font.openFromFile("ARIAL.ttf")) { 
        std::cerr << "Error loading font" << std::endl;
        return -1;
    }

    sf::Text fps_text(font);
    fps_text.setCharacterSize(20);
    fps_text.setFillColor(sf::Color::Green);
    fps_text.setPosition({10.f, 10.f});

    sf::Clock clock_fps;
    
    sf::Time time_since_last_update = sf::Time::Zero;
    int frame_count = 0;
    uint16_t const frameRate = 120;
    
    float reverse = -1;
    const int max_object = 10000;
    const float min_radius = 15.f;
    const float max_radius = 25.f;
    int object_spawn_per_click = 1;
    
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 2;
    window.setFramerateLimit(frameRate);
    sf::CircleShape circle(50.f);
    sf::Vector2f constraint_size ={static_cast<float>(window.getSize().x/2), static_cast<float>(window.getSize().y/2)};

    circle.setPosition(constraint_size);
    
    sf::Clock clock;
    clock.start();

    mySolver.SetConstraint(constraint_size, 350.f);
    mySolver.SetSimulation(frameRate);
    mySolver.SetSubStep(4);
    float spawn_cooldown = 0.0155f;

    bool run_with_zero_speed = false;

    while(window.isOpen()) {

        sf::Time dt = clock_fps.restart();
        float dtSeconds = dt.asSeconds();

        while(auto eventOpt = window.pollEvent()) {
            auto &event = *eventOpt;
            if(auto *resize = event.getIf<sf::Event::Resized>()) {
                sf::View view(sf::FloatRect({0.f, 0.f},
                             {static_cast<float>(resize->size.x), static_cast<float>(resize->size.y)}));
              window.setView(view); //mengatur ukuran baru window.))
            }

            if(event.is<sf::Event::Closed>()) {
                window.close();
            }

            if(auto *wheelScrolled = event.getIf<sf::Event::MouseWheelScrolled>()) {
                if(wheelScrolled->delta > 0) {
                    object_spawn_per_click += 1;
                } else {
                    object_spawn_per_click -= 1;
                }
            }

            if(auto *keyboard = event.getIf<sf::Event::KeyPressed>()) {
                if(keyboard->scancode == sf::Keyboard::Scancode::R) {
                    mySolver.ClearObject();
                } else if (keyboard->scancode == sf::Keyboard::Scancode::Escape) {
                    window.close();
                } else if (keyboard->scancode == sf::Keyboard::Scancode::Space) {
                    reverse *= -1;
                } else if (keyboard->scancode == sf::Keyboard::Scancode::C) {
                    mySolver.ToggleConstraint();
                } else if (keyboard->scancode == sf::Keyboard::Scancode::V) {
                    mySolver.SetVelocityToZero();
                } else if (keyboard->scancode == sf::Keyboard::Scancode::S) {
                    run_with_zero_speed = !run_with_zero_speed;
                }
            }

        } //akhir polEvent()

        time_since_last_update += dt;
        frame_count++;

        if (time_since_last_update.asSeconds() >= 0.05f) {
            float fps = frame_count / time_since_last_update.asSeconds();
            float ms = (time_since_last_update.asSeconds() / frame_count) * 1000.0f;
            std::cout << ms << std::endl;

            std::stringstream set_string;
            set_string << "FPS: " << std::fixed << std::setprecision(0) << fps << "\n"
               << "Frame Time: " << std::setprecision(2) << ms << " ms\n"
               << "Object spawn per click: " << object_spawn_per_click << " (continuesly)\n"
               << "Objects: " << mySolver.GetObjectCount();
            
            fps_text.setString(set_string.str());

            time_since_last_update = sf::Time::Zero;
            frame_count = 0;
        }



        if(sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            sf::Vector2f mouse_pos = static_cast<sf::Vector2f>(sf::Mouse::getPosition(window));
            for(int i = 0; i <= object_spawn_per_click; i++) {//loop untuk spawn multiple object per click

                if(mySolver.GetObjectCount() < max_object && mySolver.IsInConstraint(mouse_pos, radius)) {
                    float t = mySolver.GetTime();
                    
                    VerletObject& object = mySolver.AddObject(mouse_pos, radius);
                    mySolver.SetObjectVelocity(object, mySolver.SetSpeedWhenSpawn(mouse_pos) * 6.f * reverse);
                    object.m_color = Utils::ColorProcedural(t);
                }
            }

            
            // if(mySolver.GetObjectCount() < max_object && clock.getElapsedTime().asSeconds() > spawn_cooldown && mySolver.IsInConstraint(mouse_pos) && mySolver.IsConstraintOn()) {
            //     clock.restart();
            //     float radius = Utils::RandomFloat(min_radius, max_radius);
            //     float t = mySolver.GetTime();
                
            //     VerletObject& object = mySolver.AddObject(mouse_pos, 5.f);
                
            //     mySolver.setObjectVelocity(object, mySolver.SetSpeedWhenSpawn(mouse_pos) * 6.f * reverse);
            //     object.m_color = Utils::ColorProcedural(t);
            // } else if(mySolver.GetObjectCount() < max_object && clock.getElapsedTime().asSeconds() > spawn_cooldown && !mySolver.IsConstraintOn() && mySolver.IsInConstraint(mouse_pos)) {
            //     clock.restart();
            //     float radius = Utils::RandomFloat(min_radius, max_radius);
            //     float t = mySolver.GetTime();
                
            //     VerletObject& object = mySolver.AddObject(mouse_pos, 5.f);
                
            //     mySolver.setObjectVelocity(object, mySolver.SetSpeedWhenSpawn(mouse_pos) * 6.f * reverse);
            //     object.m_color = Utils::ColorProcedural(t);
            // }
        }

        if(mySolver.IsConstraintOn()) {
            window.clear(sf::Color(100, 116, 139));
        } else {
            window.clear();
        }
        mySolver.Update();
        myRenderer.render(mySolver);
        if (run_with_zero_speed) {
            mySolver.SetVelocityToZero();
        }
        window.draw(fps_text);
        window.display();
    }
}