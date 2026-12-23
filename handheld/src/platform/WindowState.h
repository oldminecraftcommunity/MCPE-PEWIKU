#pragma once

#include <fstream>
#include <iostream>
#include <string>

// How the game window looked when the game was closed
struct WindowState {
    bool fullscreen = true;
    bool maximized = false;
    // The place of the window when it is neither maximized nor fullscreen
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool hasPlace() const { return width > 0 && height > 0; }

    void read(std::istream& in) {
        std::string key;
        for (int value; in >> key >> value;) {
            if (key == "fullscreen")
                fullscreen = value != 0;
            else if (key == "maximized")
                maximized = value != 0;
            else if (key == "x")
                x = value;
            else if (key == "y")
                y = value;
            else if (key == "width")
                width = value;
            else if (key == "height")
                height = value;
        }
    }

    void write(std::ostream& out) const {
        out << "fullscreen " << fullscreen << "\nmaximized " << maximized << "\nx " << x << "\ny " << y << "\nwidth "
            << width << "\nheight " << height << '\n';
    }

    // The folder of options.txt
    void load(const std::string& folder) {
        std::ifstream file(folder + "/window.txt");
        read(file);
    }

    void save(const std::string& folder) const {
        std::ofstream file(folder + "/window.txt");
        write(file);
    }
};
