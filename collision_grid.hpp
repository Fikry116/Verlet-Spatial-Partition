#pragma once
#include "grid.hpp"
#include <vector>
#include <algorithm> 

struct CollisionCell {
    static constexpr uint8_t MAX_OBJECTS_PER_CELL = 4; 

    uint32_t object_count = 0;
    uint32_t objects[MAX_OBJECTS_PER_CELL];

    void AddObject(uint32_t object_idx) {
        if (object_count < MAX_OBJECTS_PER_CELL) {
            objects[object_count++] = object_idx;
        }
    }

    void Clear() {
        object_count = 0;
    }
};

struct CollisionGrid : public Grid<CollisionCell> {
    
    CollisionGrid(int width, int height, float cell_size)
        : Grid<CollisionCell>(width, height, cell_size) {}

    void AddObjectToCell(float x, float y, uint32_t atom_idx) {

        std::pair<int, int> coords = GetCellCoord(x, y);
        int col = coords.first;
        int row = coords.second;

        int index = GetCellIndex(col, row);
        
        if (index != -1) {
            data[index].AddObject(atom_idx);
        }
    }

    void Clear() {
        for(auto &cell : data) {
            cell.Clear();
        }
    }
};