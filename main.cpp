// Uso: ./processador_audio                         -> modo interativo no terminal
//      ./processador_audio --headless <script.txt> -> processamento em lote via script
//      ./processador_audio <entrada.wav> [saida.wav] -> processamento rápido direto

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <stdexcept>
#include <vector>


#include "cadeia_filtros.hpp"
#include "fabrica_filtros.hpp"
#include "gerenciador_arquivo_WAV.hpp"
#include "gerenciador_banco_dados.hpp"
#include "modo_headless.hpp"


namespace {

// Lê uma linha inteira do terminal (evita problemas de '\n' sobrando no buffer)
std::string ler_linha(const std::string &prompt) {
    std::cout << prompt;
    std::string linha;
    if (!std::getline(std::cin, linha)) {
        std::cout << "\nEncerrando programa." << std::endl;
        std::exit(0);
    }
    while (!linha.empty() && (linha.front() == ' ' || linha.front() == '\t')) {
        linha.erase(linha.begin());
    }
    while (!linha.empty() && (linha.back() == ' ' || linha.back() == '\t' ||
                              linha.back() == '\r' || linha.back() == '\n')) {
        linha.pop_back();
    }
    return linha;
}

// Lê um número inteiro dentro de um intervalo fechado [min_op, max_op]
int ler_opcao(const std::string &prompt, int min_op, int max_op) {
    while (true) {
        std::string texto = ler_linha(prompt);
        try {
            size_t pos = 0;
            int valor = std::stoi(texto, &pos);
            if (pos == texto.size() && valor >= min_op && valor <= max_op) {
                return valor;
            }
        } catch (...) {
        }
        std::cout << "Opcao invalida. Digite um numero entre "
                  << min_op << " e " << max_op << "." << std::endl;
    }
}




int main(int argc, char *argv[]) {
    if (argc >= 2 && std::string(argv[1]) == "--headless") {
        if (argc != 3) {
            std::cerr << "Uso: " << argv[0] << " --headless <caminho_script.txt>" << std::endl;
            return 1;
        }
        ModoHeadless headless(argv[2]);
        return headless.executar() ? 0 : 1;
    }

    std::string entrada = (argc > 1) ? argv[1] : "data/tipoe2_limpo.wav";
    std::string saida = (argc > 2) ? argv[2] : "data/saida/tipoeh.wav";

    try {
        std::cout << "Carregando: " << entrada << std::endl;
        std::unique_ptr<DadosAudio> audio = GerenciadorArquivoWav::carregar(entrada);
        std::cout << "  canais=" << audio->get_num_canais()
                  << "  taxa=" << audio->get_sample_rate() << " Hz"
                  << "  amostras=" << audio->get_num_amostras() << std::endl;

        CadeiaFiltros cadeia;
        cadeia.adicionar_filtro(std::unique_ptr<FiltroAudio>(new FiltroLimpaRuido()));
        cadeia.adicionar_filtro(std::unique_ptr<FiltroAudio>(new FiltroRealceFreq(2500.0, 6.0)));
        cadeia.adicionar_filtro(std::unique_ptr<FiltroAudio>(new FiltroVolume(1.5)));
        cadeia.adicionar_filtro(std::unique_ptr<FiltroAudio>(new FiltroEco(1000.0, 0.65)));
        cadeia.adicionar_filtro(std::unique_ptr<FiltroAudio>(new FiltroDistorcao(18.0, 0.20, 0.45)));

        std::cout << "Aplicando " << cadeia.get_quantidade() << " filtros:" << std::endl;
        for (uint32_t i = 0; i < cadeia.get_quantidade(); i++)
            std::cout << "  " << (i + 1) << ". " << cadeia.get_filtro(i)->get_tipo()
                      << " (" << cadeia.get_filtro(i)->get_parametros() << ")" << std::endl;
        cadeia.processar(*audio);

        std::filesystem::path pasta = std::filesystem::path(saida).parent_path();
        if (!pasta.empty())
            std::filesystem::create_directories(pasta);

        GerenciadorArquivoWav::exportar(saida, *audio);
        std::cout << "Exportado: " << saida << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "ERRO: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}