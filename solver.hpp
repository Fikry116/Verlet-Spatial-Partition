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
            CheckCollision(object_idx, cell.object[i]);
        }
    }

    void ProcessCell(const CollisionCell& cell, uint32_t idx) {
        for(uint32_t i = 0; i < cell.object_count; i++) {
            uint32_t atom_idx = cell.object[i];
            CheckAtomCellCollision(m_grid->data[idx], atom_idx); //currenct cell
            CheckAtomCellCollision(m_grid->data[idx-1], atom_idx); //sel kiri
            CheckAtomCellCollision(m_grid->data[idx+1], atom_idx); //sel kanan
            CheckAtomCellCollision(m_grid->data[idx - m_grid->row_count], atom_idx); //sel atas
            CheckAtomCellCollision(m_grid->data[idx - m_grid->row_count - 1], atom_idx); //sel atas kiri
            CheckAtomCellCollision(m_grid->data[idx - m_grid->row_count + 1], atom_idx); //sel atas kanan
            CheckAtomCellCollision(m_grid->data[idx + m_grid->row_count], atom_idx); //sel bawah
            CheckAtomCellCollision(m_grid->data[idx + m_grid->row_count - 1], atom_idx); //sel bawah kiri
            CheckAtomCellCollision(m_grid->data[idx + m_grid->row_count + 1], atom_idx); //sel bawah kanan
        }
    }

    void SolveCollisionGrid() {
        // Placeholder for future collision grid implementation
    }

    void CheckCollision(uint32_t object_idx1, uint32_t object_idx2) {

        constexpr float response_coef = 1.0f;
        constexpr float eps           = 0.0001f;

        VerletObject& obj_1 = m_objects[object_idx1];
        VerletObject& obj_2 = m_objects[object_idx2];

        // const sf::Vector2f o2_o1  = obj_1.m_current_position - obj_2.m_current_position;
        // const float dist2 = o2_o1.x * o2_o1.x + o2_o1.y * o2_o1.y;
        // if (dist2 < 1.0f && dist2 > eps) {
        //     const float dist          = std::sqrt(dist2);
        //     // Radius are all equal to 1.0f
        //     const float delta  = response_coef * 0.5f * (1.0f - dist);
        //     const sf::Vector2f col_vec = (o2_o1 / dist) * delta;
        //     obj_1.m_current_position += col_vec;
        //     obj_2.m_current_position -= col_vec;
        // }

        // const uint32_t object_count = m_objects.size();
        // for (uint32_t i = 0; i < object_count; ++i) {
        //     VerletObject& obj1 = m_objects[i];

        //     for (uint32_t j = i+1; j < object_count; ++j) {
        //         VerletObject& obj2 = m_objects[j];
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
            ProcessCell(m_cell, 0);
            addObjectsToGrid();
            if(m_enable_constraint) {
                ApplyConstraint();
            } else {
                WindowAsConstraint();
            }
            UpdateObject(GetStepDt());
        }
    }
};