#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include "TestWorld.h"

int main(int argc, char** argv) {
    initWorldStatics();
    return doctest::Context(argc, argv).run();
}
