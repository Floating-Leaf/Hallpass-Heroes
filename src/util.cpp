#include "util.h"

#include <random>

namespace util {

static std::mt19937& Rng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}

float RandFloat(float min, float max) {
    std::uniform_real_distribution<float> dist(min, max);
    return dist(Rng());
}

int RandInt(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(Rng());
}

}  // namespace util
