#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include "Utils.h"
#include <iostream>
#include "collision_grid.hpp"

struct VerletObject {
    sf::Vector2f m_current_position;
    sf::Vector2f m_old_position;
    sf::Vector2f acceleration = {0.f, 50.f};
    float m_radius = 10.f;
    sf::Color m_color = sf::Color::White;

    VerletObject(sf::Vector2f current_position_, float radius_) 
        : m_current_position(current_position_),
          m_radius(radius_) {}

    void Update(float dt) {
        const sf::Vector2f displacement = m_current_position - m_old_position;

        m_old_position = m_current_position;

        float friction = 0.995f; 
        
        m_current_position = m_current_position + (displacement * friction) + acceleration * (dt*dt);
        acceleration = {0.f, 0.f};

    }

    void Accelerate(sf::Vector2f v) {
        acceleration = v;
    }

    void SetVelocity(sf::Vector2f speed, float dt) {
        m_old_position = m_current_position + speed * dt;
    }

    void AddVelocity(sf::Vector2f v, float dt) {
        m_current_position -= v;
    }

    [[nodiscard]]
    sf::Vector2f GetVelocity(float dt) {
        return (m_current_position - m_old_position) / dt;
    }

    sf::Vector2f GetPosition() {
        return m_current_position;
    }

    float GetRadius() {
        return m_radius;
    }
 
};

class Solver {
private:
    uint32_t                  m_sub_steps           = 1;
    sf::Vector2f              m_gravity             = {0, 1000.0f};
    sf::Vector2f              m_constraint_center;
    std::vector<VerletObject> m_objects;
    float                     m_constraint_radius   = 400.0f;
    float                     m_time                = 0.0f;
    float                     m_frame_dt            = 0.0f;
    bool                      m_enable_constraint   = true;
    CollisionGrid*            m_grid      = nullptr;
    CollisionCell             m_cell;  
    
    void ApplyConstraint() {
        for(auto &obj : m_objects) {
            sf::Vector2f v = m_constraint_center - obj.GetPosition();
            float distance = Utils::Magnitude(v);
            float max_distance = m_constraint_radius - obj.GetRadius();
    
            if(distance > max_distance) {
                sf::Vector2f normal = Utils::Normalize(v);
                obj.m_current_position = m_constraint_center - normal * (m_constraint_radius - obj.GetRadius());
            }
        }
    }
    
    void ApplyGravity() {
        for(auto &obj : m_objects) {
            obj.Accelerate(m_gravity);
        }
    }

    void WindowAsConstraint() {
        for(auto &obj : m_objects) {
            sf::Vector2f pos = obj.GetPosition();
            float radius = obj.GetRadius();

            if(pos.x - radius < 0.f) {
                obj.m_current_position.x = radius;
            } else if(pos.x + radius > Utils::width) {
                obj.m_current_position.x = Utils::width - radius;
            }

            if(pos.y - radius < 0.f) {
                obj.m_current_position.y = radius;
            } else if(pos.y + radius > Utils::height) {
                obj.m_current_position.y = Utils::height - radius;
            }
        }
    }

    void CheckAtomCellCollision(const CollisionCell& cell, uint32_t object_idx) {
        for(uint32_t i = 0; i < cell.object_count; i++) {
            // 1. Ambil ID object yang beneran ada di cell itu
            uint32_t target_obj_idx = cell.object[i]; 

            // 2. SAFETY CHECK: Jangan berantem sama diri sendiri
            // Kalau lo ngecek cell tempat lo berada, ID lo bakal ketemu lagi.
            // Jaraknya bakal 0, terus nanti dibagi 0 (NaN/Crash).
            if (object_idx == target_obj_idx) continue; 

            // 3. Cek tabrakan pake ID yang bener
            CheckCollision(object_idx, target_obj_idx);
        }
    }

    void ProcessCell(uint32_t row, uint32_t col) {
        int current_idx = m_grid->GetCellIndex(row, col);
        // Safety check kalau entah kenapa index ngaco
        if (current_idx == -1) return; 

        const CollisionCell& current_cell = m_grid->data[current_idx];

        // Loop object di cell ini
        for(uint32_t i = 0; i < current_cell.object_count; i++) {
            uint32_t atom_idx = current_cell.object[i];

            // Cek Tetangga (3x3 area sekitar cell ini)
            for (int dx = -1; dx <= 1; dx++) {
                for (int dy = -1; dy <= 1; dy++) {
                    // Skip diri sendiri kalau mau (dx=0 dy=0), atau biarin aja
                    
                    int neighbor_col = col + dx;
                    int neighbor_row = row + dy;

                    // INI KUNCINYA: Cek valid gak sebelum akses!
                    if (m_grid->CheckValidCell(neighbor_col, neighbor_row)) {
                        int neighbor_idx = m_grid->GetCellIndex(neighbor_col, neighbor_row);
                        CheckAtomCellCollision(m_grid->data[neighbor_idx], atom_idx);
                    }
                }
            }
        }
    }

    void SolveCollisionGrid() {
        // Placeholder for future collision grid implementation
        for (int y = 0; y < m_grid->grid_height; y++) {
            for (int x = 0; x < m_grid->grid_width; x++) {
                ProcessCell(x, y);
            }
        }
    }

    void CheckCollision(uint32_t object_idx1, uint32_t object_idx2) {

        constexpr float response_coef = 1.0f;
        constexpr float eps           = 0.0001f;

        VerletObject& obj_1 = m_objects[object_idx1];
        VerletObject& obj_2 = m_objects[object_idx2];
        sf::Vector2f delta_pos = obj_1.GetPosition() - obj_2.GetPosition();
        
        float dist_sqrd = Utils::MagnitudeSqrd(delta_pos);
        float min_dist = obj_1.GetRadius() + obj_2.GetRadius();
        float min_dist_sqrd = min_dist * min_dist;


        if (dist_sqrd < min_dist_sqrd) {
            float dist = sqrt(dist_sqrd); 
            
            sf::Vector2f normal = (dist > 0.0001f) ? delta_pos / dist : sf::Vector2f(1, 0); 
            
            float overlap = min_dist - dist; 

            sf::Vector2f correction = normal * (overlap * 0.5f);
            
            obj_1.m_current_position += correction;
            obj_2.m_current_position -= correction; 
        }
    }

    void UpdateObject(float dt) {
        for(auto& obj : m_objects) {
            obj.Update(dt);
        }
    }
    
public:

    Solver() = default;

    Solver(CollisionGrid* collision_grid)
        : m_grid(collision_grid) {}


    void addObjectsToGrid() {
        m_grid->Clear();
        // Safety border to avoid adding object outside the grid
        uint32_t i{0};
        for (const VerletObject& obj : m_objects) {
            if (obj.m_current_position.x > 1.0f && obj.m_current_position.x < m_grid->grid_width - 1.0f &&
                obj.m_current_position.y > 1.0f && obj.m_current_position.y < m_grid->grid_height - 1.0f) {
                m_grid->AddObjectToCell(static_cast<int32_t>(obj.m_current_position.x), static_cast<int32_t>(obj.m_current_position.y), i);
            }
            ++i;
        }
    }

    bool IsInConstraint(sf::Vector2f mouse_pos) {
        float distance_center_to_mouse = Utils::DistanceTwoPoint(m_constraint_center, mouse_pos);
        if(distance_center_to_mouse <= m_constraint_radius - 2.49 && m_enable_constraint) {
            return true;
        } else if(!m_enable_constraint          && 
                  mouse_pos.x <= Utils::width   && 
                  mouse_pos.y <= Utils::height  && 
                  mouse_pos.x >= 0              && 
                  mouse_pos.y >= 0) {
            return true;
        }
        return false;
    }
    
    VerletObject& AddObject(sf::Vector2f pos, float radius) {
        return m_objects.emplace_back(pos, radius);
    }

    void SetSubStep(int sub_step) {
        m_sub_steps = sub_step;
    }

    void ClearObject() {
        m_objects.clear();
    }

    void SetSimulation(float dt) {
        m_frame_dt = 1.f / dt;
    }

    void setObjectVelocity(VerletObject& object, sf::Vector2f speed) {
        object.SetVelocity(speed, GetStepDt());
        object.AddVelocity(speed, GetStepDt());
    }

    [[nodiscard]]
    sf::Vector3f GetConstraint() const
    {
        return {m_constraint_center.x, m_constraint_center.y, m_constraint_radius};
    }

    [[nodiscard]]
    const std::vector<VerletObject>& getObjects() const
    {
        return m_objects;
    }

    void ToggleConstraint() {
        m_enable_constraint = !m_enable_constraint;
    }

    bool IsConstraintOn() {
        return m_enable_constraint;
    }

    uint32_t GetObjectCount() {
        return m_objects.size();
    }

    [[nodiscard]] /**Mereturn delta time */
    float GetStepDt() const
    {
        return m_frame_dt / static_cast<float>(m_sub_steps);
    }


    void SetConstraint(sf::Vector2f position, float radius) {
        m_constraint_center = position;
        m_constraint_radius = radius;
    }
    
    float GetTime() {
        return m_time;
    }

    sf::Vector2f SetSpeedWhenSpawn(sf::Vector2f mouse_pos) {
        sf::Vector2f direction = m_constraint_center - mouse_pos;
        direction = Utils::Normalize(direction);
        return direction;
    }

    void Update() {
        m_time += m_frame_dt;

        for(int i = 0; i < m_sub_steps; i++) {
            ApplyGravity();
            // CheckCollision();
            addObjectsToGrid();
            // ProcessCell(m_cell, 0);
            SolveCollisionGrid();
            if(m_enable_constraint) {
                ApplyConstraint();
            } else {
                WindowAsConstraint();
            }
            UpdateObject(GetStepDt());
        }
    }
};