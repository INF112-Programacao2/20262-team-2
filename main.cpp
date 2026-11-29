#include <iostream>
#include <string>
#include "modo_headless.hpp"

int main(int argc, char **argv) {
    if (argc >= 2 && std::string(argv[1]) == "--headless") {
        if (argc != 3) {
            std::cerr << "Uso: " << argv[0] << " --headless <script.txt>" << std::endl;
            return 1;
        }

        ModoHeadless headless(argv[2]);
        bool ok = headless.executar();
        return ok ? 0 : 1;
    }

    std::cout << "Modo interativo / GUI ainda nao iniciado." << std::endl;
    return 0;
}