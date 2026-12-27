#include <fstream>
#include <iostream>

const int MAX_VALUE = 255;
const int WIDTH = 256;
const int HEIGHT = 256;

// Writes gradient.ppm (red increases downwards, blue to the right) to check
// the PPM format and the viewer.
int main() {
    std::ofstream file("gradient.ppm"); // making the file containing gradient

    if (!file.is_open()) {
        std::cerr << "Error creating file\n";
        return 1;
    }

    // generating the ppm header
    file << "P3\n";
    file << WIDTH << " " << HEIGHT << "\n";
    file << MAX_VALUE << "\n";

    for (int i = 1; i <= HEIGHT; i++) {
        for (int j = 1; j <= WIDTH; j++) {
            double gradient_height = (double) i / HEIGHT;
            double gradient_width = (double) j / WIDTH;
            int red = gradient_height * MAX_VALUE;
            int blue = gradient_width * MAX_VALUE;

            file << red << " " << 0 << " " << blue << " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}
