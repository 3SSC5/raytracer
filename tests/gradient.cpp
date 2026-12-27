#include <fstream>
#include <iostream>

// Writes gradient.ppm: red increases downwards and blue increases to the
// right. Useful for checking the PPM output and the viewer.

const int MAX_VALUE = 255;
const int WIDTH = 256;
const int HEIGHT = 256;

int main() {
    std::ofstream file("gradient.ppm");

    if (!file.is_open()) {
        std::cerr << "Error creating file\n";
        return 1;
    }

    // PPM header
    file << "P3\n";
    file << WIDTH << " " << HEIGHT << "\n";
    file << MAX_VALUE << "\n";

    for (int i = 1; i <= HEIGHT; i++) {
        for (int j = 1; j <= WIDTH; j++) {
            double gradient_height = static_cast<double>(i) / HEIGHT;
            double gradient_width = static_cast<double>(j) / WIDTH;
            int red = gradient_height * MAX_VALUE;
            int blue = gradient_width * MAX_VALUE;

            file << red << " " << 0 << " " << blue << " ";
        }

        file << "\n";
    }

    return 0;
}
