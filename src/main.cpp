// APPEXPlayer - Main entry point (development)
// Starts engine-core in standalone mode.

#include "engine-core/Engine.hpp"
#include <cstdio>

int main() {
    printf("APPEXPlayer v0.1.0 (development build)\n");
    printf("========================================\n\n");

    appex::Engine engine;
    int result = engine.Run();

    printf("\nEngine exited with code: %d\n", result);
    return result;
}
