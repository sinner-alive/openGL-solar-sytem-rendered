// ============================================================
//  CosmosEngine — Real-Time Simulated Universe
//  main.cpp
// ============================================================
#include "core/Engine.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    std::cout << R"(
  ██████╗ ██████╗ ███████╗███╗   ███╗ ██████╗ ███████╗
 ██╔════╝██╔═══██╗██╔════╝████╗ ████║██╔═══██╗██╔════╝
 ██║     ██║   ██║███████╗██╔████╔██║██║   ██║███████╗
 ██║     ██║   ██║╚════██║██║╚██╔╝██║██║   ██║╚════██║
 ╚██████╗╚██████╔╝███████║██║ ╚═╝ ██║╚██████╔╝███████║
  ╚═════╝ ╚═════╝ ╚══════╝╚═╝     ╚═╝ ╚═════╝ ╚══════╝
     E N G I N E  —  Real-Time Simulated Universe
)" << std::endl;

    try {
        CosmosEngine::Engine engine;
        engine.init(1600, 900, "CosmosEngine");
        engine.run();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
