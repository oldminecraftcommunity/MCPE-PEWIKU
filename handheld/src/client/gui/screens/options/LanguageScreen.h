#pragma once

#include "../MenuScreen.h"
#include "../../components/ScrollList.h"

class LanguageScreen : public MenuScreen
{
public:
    LanguageScreen();
    void init() override;
    void setupPositions() override;

protected:
    void close() override;
    void keyPressed(int key) override;

private:
    struct Row {
        Button* button; // owned by the list
        std::string code;
    };

    void choose(int index);

    ScrollList languages;
    std::vector<Row> rows;
    int chosenRow = 0;
};
