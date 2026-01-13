#pragma once
#include <vector>
#include <cmath>

template<typename T>
struct Grid {
    int width_pixel;
    int height_pixel;
    float cell_size;
    
    int cols; 
    int rows; 
    
    std::vector<T> data;

    Grid() = default;

    Grid(int width_px, int height_px, float cell_size_)
        : width_pixel(width_px)
        , height_pixel(height_px)
        , cell_size(cell_size_) 
    {
        cols = static_cast<int>(std::ceil(width_pixel / cell_size));
        rows = static_cast<int>(std::ceil(height_pixel / cell_size));
        
        data.resize(cols * rows);
    }

    bool CheckValidCell(int col, int row) const {
        return (col >= 0 && col < cols && row >= 0 && row < rows);
    }

    int GetCellIndex(int col, int row) const {
        if(!CheckValidCell(col, row)) {
            return -1; 
        }
        return row * cols + col;
    }
    
    std::pair<int, int> GetCellCoord(float x, float y) const {
        return {
            static_cast<int>(x / cell_size),
            static_cast<int>(y / cell_size)
        };
    }
};