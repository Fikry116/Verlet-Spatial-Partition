#pragma once
#include <vector>
#include "Utils.h"
#include "solver.hpp"
#include "grid.hpp"

struct CollisionCell {
    static constexpr uint8_t MAX_OBJECTS_PER_CELL = 4;
    static constexpr uint8_t MAX_CELL_IDX = MAX_OBJECTS_PER_CELL - 1;

    uint32_t object_count = 0;
    uint32_t object[MAX_OBJECTS_PER_CELL] = {0};


    void Clear() {
        object_count = 0u;
    }

    void AddObject(uint32_t object_idx) {
        if(object_count < MAX_OBJECTS_PER_CELL) {
            object[object_count] = object_idx;
            object_count++;
        }
    }

    void RemoveObject(uint32_t object_idx) {
        for(uint8_t i = 0; i < object_count; i++) {
            if(object[i] == object_idx) {
                object[i] = object[object_count - 1];
                object_count--;
                return;
            }
        }
    }
};

struct CollisionGrid : public Grid<CollisionCell> {
    CollisionGrid() {
        Grid<CollisionCell>();
    } 

    CollisionGrid(int width, int height, float cell_size)
        : Grid<CollisionCell>(cell_size, static_cast<int>(std::ceil(width / cell_size)), static_cast<int>(std::ceil(height / cell_size))) {
    }

    void AddObjectToCell(uint32_t x, uint32_t y, uint32_t atom) {
        int cell_col = static_cast<int>(x / cell_size);
        int cell_row = static_cast<int>(y / cell_size);
        int cell_index = GetCellIndex(cell_col, cell_row);
        if(cell_index != -1) {
            data[cell_index].AddObject(atom);
        }
    }

    void Clear() {
        for(auto &cell : data) {
            cell.object_count = 0;
        }
    }
};