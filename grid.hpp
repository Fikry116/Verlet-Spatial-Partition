#include <vector>
#include "solver.hpp"
#include <cmath>

template<typename T>
struct Grid {
    float cell_size;
    int grid_width;
    int grid_height;
    int row_count;
    int col_count;
    std::vector<T> data;

    Grid() = default;

    Grid(float cell_size_, int width, int height)
        : cell_size(cell_size_)
        , grid_width(width)
        , grid_height(height) {
        data.resize(grid_width * grid_height);
        row_count = std::ceil(grid_height/cell_size);
        col_count = std::ceil(grid_width/cell_size);   
    }

    bool CheckValidCell(int col, int row) const {
        return (col >= 0 && col < grid_width && row >= 0 && row < grid_height);
    }

    int GetCellIndex(int col, int row) const {
        if(!CheckValidCell(col, row)) {
            return -1; // Invalid index
        }
        return row * grid_width + col;
    }
};