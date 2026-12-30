#include <array>
#include <cmath>
#include <vector>
#include <utility>
#include <string>
#include <iostream>
#include <chrono>
#include <thread>

using Vec3 = std::array<double, 3>;
using Mat3 = std::array<std::array<double, 3>, 3>;

/*
    Multiplication for 3x3 Matrix with another 3x3 Matrix.

    Take input of 2 Mat3
    Returns a 3x3 Matrix.
*/
Mat3 mul(const Mat3& A, const Mat3& B) {
    // Mat3 C{} initializes the 3x3 matrix with all 0, 
    // as opposed to **Mat3 C**; which would initializes it with garbage values.
    Mat3 C{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                C.at(i).at(j) += A.at(i).at(k) * B.at(k).at(j);
    return C;
}

/*
    Multiplication for 3x3 Matrix with a 1x3 Vector.

    Take input of 1 Mat3 and 1 Vec3
    Returns a 3x1 Vector (M*v).
*/
Vec3 mulMatVec(const Mat3& M, const Vec3& v) {
    Vec3 x{};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; ++j)
            x.at(i) += M.at(i).at(j) * v.at(j); 
    return x;
}

/*
    Linear Transformation that is a rotation matrix with y as the axis of rotation.

    Takes an input of an angle theta.
    Returns a 3x3 matrix of a transformation matrix.
*/
Mat3 rotY(double theta) {
    // Apparently it needs double {{}} because std::array is a struct wrapping of C-style array.
    return {{    
        {std::cos(theta), 0, std::sin(theta)},
        {0, 1, 0},
        {-std::sin(theta), 0, std::cos(theta)}
        }
    };
}

/*
    Linear Transformation that is a rotation matrix with x as the axis of rotation.

    Takes an input of an angle theta.
    Returns a 3x3 matrix of a transformation matrix.
*/
Mat3 rotX(double theta) {
    return {{    
        {1, 0, 0},
        {0, std::cos(theta), -std::sin(theta)},
        {0, std::sin(theta), std::cos(theta)}
        }
    };
}

std::vector<Vec3> initCube() {
    std::vector<Vec3> vectors;
        for (int x: {-1, 1})
            for (int y: {-1,1})
                for(int z: {-1, 1})
                    vectors.push_back({(double)x, (double)y, (double)z});
    return vectors;
}

//unused
std::vector<Vec3> initPolyhedron() {
    std::vector<Vec3> vectors;
        for (int x: {-1, 1})
            for (int y: {-1,1})
                for(int z: {0})
                    vectors.push_back({(double)x, (double)y, (double)z});
        vectors.push_back({(double)0, (double)0, (double)1});
    return vectors;
}

std::vector<std::pair<int,int>> initEdges(const std::vector<Vec3>& vectors) {
    // difference of 0 same vector, of 1 the cube's edge (rusuk in id), of 2 an edge between faces of a side, of 3 an edge through the cube.
    std::vector<std::pair<int,int>> edges;
    // a and b are indices from the vectors (0 through 7)
    for (int a = 0; a < 8; ++a)
    // b = a + 1 so the loop doesn't check the same pair of vector twice
        for (int b = a + 1; b < 8; ++b) {
            int diff = 0;
            for (int k = 0; k < 3; ++k)
                if (vectors.at(a).at(k) != vectors.at(b).at(k)) ++diff;
            //store the pair of vector if the difference between the coordinate is only one
            if (diff == 1) edges.push_back({a, b});
        }

    return edges;
}

std::vector<std::array<double, 2>> rotateAndProjectTo2D(const Mat3& transformation_matrix, const std::vector<Vec3>& vectors, const int width, const int height, const double scale_factor, const double camera_distance, const double rotation_angle) {
    std::vector<std::array<double, 2>> screen_points;

    for (const Vec3& vector: vectors) {
        Vec3 rotated_vector = mulMatVec(transformation_matrix, vector);
        screen_points.push_back({
            // These uses projection math
            (width / 2.0) + ((2 * scale_factor * rotated_vector.at(0)) / (rotated_vector.at(2) + camera_distance)),
            (height / 2.0) + ((scale_factor * rotated_vector.at(1)) / (rotated_vector.at(2) + camera_distance))
        });
    }

    return screen_points;
}

bool isInsideDisplay(const int column, const int row, const int width, const int height) {
    return (column >= 0 && column < width && row >= 0 && row < height);
}

void drawString(const std::vector<std::array<double, 2>>& screen_points, const std::vector<std::pair<int,int>>& edges, const int steps_per_edge, const int width, const int height, std::vector<std::string>& grid) {
    // structured binding takes a pair of value and store them into i and j, C++17 feature.
    for (auto [start_corner, end_corner] : edges)
        for (int step = 0; step <= steps_per_edge; ++step) {
            // omit the cast to double to see the point only on the corners! neat!
            double fraction = (double)step / steps_per_edge;

            int column = (int)(screen_points.at(start_corner).at(0) * (1 - fraction) + screen_points.at(end_corner).at(0) * fraction);
            int row = (int)(screen_points.at(start_corner).at(1) * (1 - fraction) + screen_points.at(end_corner).at(1) * fraction);

            if (isInsideDisplay(column, row, width, height)) grid.at(row).at(column) = '#';
        }
}

int main() {
    // initializes 8 corners of the cube stored in Vec3
    std::vector<Vec3> vectors = initCube();

    // initialzes 12 edges by seeing how many different coordinates between two vectors.
    std::vector<std::pair<int,int>> edges = initEdges(vectors);

    // 1 unit equals 1 char for these two:
    const int WIDTH = 60, HEIGHT = 30;
    const double scale_factor = 24, camera_distance = 4;

    // rotation_angle in radians
    for (double rotation_angle = 0;; rotation_angle += 0.05) {
        // composition of rotation respect to x axis and rotation respect to y axis
        Mat3 composition_matrix = mul(rotX(rotation_angle), rotY(rotation_angle));

        std::vector<std::array<double, 2>> screen_points = rotateAndProjectTo2D(composition_matrix, vectors, WIDTH, HEIGHT, scale_factor, camera_distance, rotation_angle);

        // More steps, more clearer
        const int STEPS_PER_EDGE = 60;

        //ansi escape code to clear the entire screen
        std::cout << "\033[2J";

        std::vector<std::string> grid(HEIGHT, std::string(WIDTH, ' '));
        // structured binding takes a pair of value and store them into i and j, C++17 feature.
        drawString(screen_points, edges, STEPS_PER_EDGE, WIDTH, HEIGHT, grid);
        
        // ansi escape code to move the cursor to the top left of the terminal
        std::cout << "\033[H";
        for (const auto& row : grid) std::cout << row << '\n';
        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
    }
}