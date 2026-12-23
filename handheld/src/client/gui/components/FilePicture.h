#pragma once

#include "../GuiComponent.h"
#include <string>

class Textures;

// A picture that the game has saved, loaded for as long as the object lives. It is smooth in any size.
class FilePicture : public GuiComponent
{
public:
    FilePicture(Textures& textures, const std::string& path);
    ~FilePicture() override;

    bool isLoaded() const { return loaded; }
    void draw(const IntRectangle& area);

private:
    FilePicture(const FilePicture&);
    FilePicture& operator=(const FilePicture&);

    Textures& textures;
    const std::string path;
    bool loaded;
};
