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
        const sf::Vector2f velocity = m_current_position - m_old_position; //hitung perpindahan dari posisi lama ke posisi sekarang

        m_old_position = m_current_position; //simpan posisi sekarang sebagai posisi lama untuk frame berikutnya

        float friction = 0.9975f; //hambatan udara
        
        // Verlet Integration formula
        m_current_position = m_current_position + (velocity * friction) +  acceleration * (dt*dt); 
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
    uint16_t                  m_max_objects        = 10000;
    sf::Vector2f              m_gravity             = {0, 500.f};
    sf::Vector2f              m_constraint_center;
    std::vector<VerletObject> m_objects;
    float                     m_constraint_radius   = 400.0f;
    float                     m_time                = 0.0f;
    float                     m_frame_dt            = 0.0f;
    bool                      m_enable_constraint   = true;
    CollisionGrid*            m_grid      = nullptr;
    CollisionCell             m_cell;  

    
    void CircleConstraint() {
        for(auto &obj : m_objects) {
            sf::Vector2f v = m_constraint_center - obj.GetPosition();
            float distance = Utils::Magnitude(v);
            float max_distance = m_constraint_radius - obj.GetRadius();
    
            if(distance > max_distance) {
                sf::Vector2f normal_vector = Utils::Normalize(v);
                obj.m_current_position = m_constraint_center - normal_vector * (m_constraint_radius - obj.GetRadius());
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
            uint32_t target_obj_idx = cell.objects[i]; 

            if (object_idx == target_obj_idx) continue; 

            CheckCollision(object_idx, target_obj_idx);
        }
    }

    void CheckPartitionCollisionEveryCell(int col, int row) {
        int current_idx = m_grid->GetCellIndex(col, row);
        if (current_idx == -1) return;

        const CollisionCell& current_cell = m_grid->data[current_idx];

        for(uint32_t i = 0; i < current_cell.object_count; i++) {
            uint32_t atom_idx = current_cell.objects[i]; 

            // Cek 9 kotak sekitar (3x3)
            for (int dx = -1; dx <= 1; dx++) {
                for (int dy = -1; dy <= 1; dy++) {
                    int neighbor_col = col + dx;
                    int neighbor_row = row + dy;
                    
                    int neighbor_idx = m_grid->GetCellIndex(neighbor_col, neighbor_row);
                    
                    if (neighbor_idx != -1) {
                        CheckAtomCellCollision(m_grid->data[neighbor_idx], atom_idx);
                    }
                }
            }
        }
    }

    void CheckPartitionCollision() {
        for (int y = 0; y < m_grid->rows; y++) {
            for (int x = 0; x < m_grid->cols; x++) {
                CheckPartitionCollisionEveryCell(x, y);
            }
        }
    }

    void CheckCollision(uint32_t object_idx1, uint32_t object_idx2) {

        VerletObject& obj_1 = m_objects[object_idx1];
        VerletObject& obj_2 = m_objects[object_idx2];
        sf::Vector2f delta_pos = obj_1.GetPosition() - obj_2.GetPosition(); //hitung jarak antara dua objek dalam vektor
        
        float dist_sqrd = Utils::MagnitudeSqrd(delta_pos); //hitung jarak kuadrat antara dua objek
        float min_dist = obj_1.GetRadius() + obj_2.GetRadius(); //jarak minimum agar tidak bertabrakan
        float min_dist_sqrd = min_dist * min_dist; //jarak minimum kuadrat agar tidak bertabrakan


        if (dist_sqrd < min_dist_sqrd) { //jika jarak kuadrat antara dua objek lebih kecil dari jarak minimum kuadrat
            float dist = sqrt(dist_sqrd);  //hitung jarak sebenarnya antara dua objek
            
            sf::Vector2f normal = (dist > 0.0001f) ? delta_pos / dist : sf::Vector2f(1, 0); //normalisasi vektor delta_pos
            float overlap = min_dist - dist;  //hitung seberapa dalam dua objek saling bertabrakan

            sf::Vector2f correction = normal * (overlap * 0.5f); //hitung koreksi posisi untuk memisahkan dua objek
            
            obj_1.m_current_position += correction; //geser posisi objek pertama
            obj_2.m_current_position -= correction; //geser posisi objek kedua
        }
    }

    void UpdateObject(float dt) {
        for(auto& obj : m_objects) {
            obj.Update(dt);
        }
    }

    //paralel processing pake multithreading (rencana fitur masa depan)
    
public:

    Solver() = default;

    Solver(CollisionGrid* collision_grid)
        : m_grid(collision_grid) {
            m_objects.reserve(m_max_objects);
        }


void AddObjectToGrid() {
        m_grid->Clear();
        
        uint32_t idx = 0;
        for (const VerletObject& obj : m_objects) {
            m_grid->AddObjectToCell(obj.m_current_position.x, obj.m_current_position.y, idx);
            idx++;
        }
    }

    bool IsInConstraint(sf::Vector2f mouse_pos, float radius) {
        float distance_center_to_mouse = Utils::DistanceTwoPoint(m_constraint_center, mouse_pos);
        
        if(distance_center_to_mouse <= m_constraint_radius - radius && m_enable_constraint) {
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

    void SetSimulation(uint32_t dt) {
        m_frame_dt = 1.f / dt;
    }

    void SetObjectVelocity(VerletObject& object, sf::Vector2f speed) {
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

    void SetVelocityToZero() {
        for(auto &obj : m_objects) {
            obj.SetVelocity({0.f, 0.f}, GetStepDt());
        }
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
            AddObjectToGrid();
            CheckPartitionCollision();
            if(m_enable_constraint) {
                CircleConstraint();
            } else {
                WindowAsConstraint();
            }
            UpdateObject(GetStepDt());
        }
    }
};