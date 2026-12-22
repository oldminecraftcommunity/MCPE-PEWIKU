#include <doctest/doctest.h>

#include "world/level/chunk/DataLayer.h"

TEST_CASE("setAll gives every cell the value") {
    DataLayer layer(16);
    for (int value = 0; value < 16; ++value) {
        layer.setAll(value);
        for (int cell = 0; cell < 16; ++cell) {
            CAPTURE(cell);
            CHECK(layer.get(cell) == value);
        }
    }
}
