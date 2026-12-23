#include "ClientId.h"

#include <climits>
#include <random>

constexpr int MAX_COPIES = 100;

static std::string getFileName(int copyNumber) {
    return "/clientId" + (copyNumber == 1 ? "" : std::to_string(copyNumber)) + ".txt";
}

static int makeUp() {
    std::random_device random;
    return std::uniform_int_distribution<int>(1, INT_MAX)(random);
}

ClientId::ClientId(const std::string& folder) : copyNumber(1), id(0) {
    while (!file.open(folder + getFileName(copyNumber))) {
        if (++copyNumber <= MAX_COPIES) continue;
        // The folder is read only: the id is for this run
        copyNumber = 1;
        id = makeUp();
        return;
    }

    if (fscanf(file.get(), "%d", &id) == 1 && id != 0) return;
    id = makeUp();
    rewind(file.get());
    fprintf(file.get(), "%d\n", id);
    fflush(file.get());
}
