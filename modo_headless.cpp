#include "modo_headless.hpp"
#include "gerenciador_arquivo_WAV.hpp"
#include "filtro_cortador.hpp"
#include "filtro_distorcao.hpp"
#include "filtro_eco.hpp"
#include "filtro_estereo_mono.hpp"
#include "filtro_ganho_canal.hpp"
#include "filtro_limpa_ruido.hpp"
#include "filtro_normalizador_volume.hpp"
#include "filtro_realce_freq.hpp"
#include "filtro_volume.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

ModoHeadless::ModoHeadless(const std::string &caminho_script)
    : caminho_script(caminho_script), sucessos(0), falhas(0) {
}

bool ModoHeadless::executar() {
    std::ifstream arquivo(caminho_script);
    if (!arquivo.is_open()) {
        std::cerr << "Erro: nao foi possivel abrir o script: " << caminho_script << std::endl;
        return false;
    }

    std::string linha;
    int num_linha = 0;
    while (std::getline(arquivo, linha)) {
        ++num_linha;
        interpretar_linha(linha, num_linha);
    }

    arquivo.close();
    exibir_resumo();
    return falhas == 0;
}

bool ModoHeadless::interpretar_linha(const std::string &linha, int num_linha) {
    std::istringstream iss(linha);
    std::string comando;

    if (!(iss >> comando) || comando[0] == '#') {
        return true;
    }

    if (comando == "carregar") {
        std::string caminho;
        if (!(iss >> caminho)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o caminho do arquivo para carregar." << std::endl;
            falhas++;
            return false;
        }

        try {
            audio_atual = GerenciadorArquivoWav::carregar(caminho);
            cadeia.limpar();
            nomes_filtros.clear();
            std::cout << "Arquivo carregado: " << caminho << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            audio_atual.reset();
            falhas++;
            return false;
        }
    }

    if (comando == "filtro") {
        std::string nome_filtro;
        if (!(iss >> nome_filtro)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o nome do filtro." << std::endl;
            falhas++;
            return false;
        }

        std::vector<double> parametros;
        double valor;
        while (iss >> valor) {
            parametros.push_back(valor);
        }

        if (!iss.eof()) {
            std::cerr << "Erro na linha " << num_linha
                      << ": falha no filtro '" << nome_filtro
                      << "' (parametro invalido)." << std::endl;
            falhas++;
            return false;
        }

        try {
            std::unique_ptr<FiltroAudio> filtro = criar_filtro(nome_filtro, parametros);
            if (filtro == nullptr) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha no filtro '" << nome_filtro << "'." << std::endl;
                falhas++;
                return false;
            }

            if (!cadeia.adicionar_filtro(std::move(filtro))) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha ao adicionar o filtro '" << nome_filtro
                          << "' na cadeia." << std::endl;
                falhas++;
                return false;
            }

            nomes_filtros.push_back(nome_filtro);
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha
                      << ": falha no filtro '" << nome_filtro
                      << "' -> " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    if (comando == "exportar") {
        std::string caminho;
        if (!(iss >> caminho)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o caminho de saida para exportar." << std::endl;
            falhas++;
            return false;
        }

        bool sobrescrever = false;
        std::string opcao;
        if (iss >> opcao) {
            if (opcao == "sobrescrever") {
                sobrescrever = true;
            } else {
                std::cerr << "Erro na linha " << num_linha
                          << ": opcao invalida em exportar '" << opcao << "'." << std::endl;
                falhas++;
                return false;
            }
        }

        if (audio_atual == nullptr) {
            std::cerr << "Erro na linha " << num_linha
                      << ": nenhum audio foi carregado antes de exportar." << std::endl;
            falhas++;
            return false;
        }

        uint32_t qtd_filtros = cadeia.get_quantidade();
        int aplicados_neste_audio = 0;

        for (uint32_t i = 0; i < qtd_filtros; ++i) {
            FiltroAudio *f = cadeia.get_filtro(i);
            std::string nome_atual = nomes_filtros[i];

            if (f == nullptr) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha ao aplicar o filtro '" << nome_atual
                          << "' (ponteiro nulo)." << std::endl;
                falhas++;
                continue;
            }

            try {
                f->processar(*audio_atual);
                sucessos++;
                aplicados_neste_audio++;
            } catch (const std::exception &e) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha ao aplicar o filtro '" << nome_atual
                          << "' -> " << e.what() << std::endl;
                falhas++;
            }
        }

        try {
            GerenciadorArquivoWav::exportar(caminho, *audio_atual, sobrescrever);
            cadeia.limpar();
            nomes_filtros.clear();

            std::cout << "Arquivo exportado: " << caminho
                      << " (" << aplicados_neste_audio << " filtro(s) aplicado(s))" << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            cadeia.limpar();
            nomes_filtros.clear();
            falhas++;
            return false;
        }
    }

    std::cerr << "Erro na linha " << num_linha
              << ": comando desconhecido '" << comando << "'." << std::endl;
    falhas++;
    return false;
}

std::unique_ptr<FiltroAudio> ModoHeadless::criar_filtro(const std::string &nome,
                                                        const std::vector<double> &parametros) {
    if (nome == "volume") {
        if (parametros.size() != 1) {
            std::cerr << "Uso esperado: filtro volume <multiplicador>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(new FiltroVolume(parametros[0]));
    }

    if (nome == "distorcao" || nome == "distorção") {
        if (parametros.size() != 3) {
            std::cerr << "Uso esperado: filtro distorcao <drive> <limite> <reducao>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(
            new FiltroDistorcao(parametros[0], parametros[1], parametros[2]));
    }

    if (nome == "limpa_ruido") {
        if (parametros.empty()) {
            return std::unique_ptr<FiltroAudio>(new FiltroLimpaRuido());
        }
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroLimpaRuido(parametros[0], parametros[1]));
        }
        std::cerr << "Uso esperado: filtro limpa_ruido [corte_grave_hz corte_agudo_hz]" << std::endl;
        return nullptr;
    }

    if (nome == "realce_frec" || nome == "realce_freq") {
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroRealceFreq(parametros[0], parametros[1]));
        }
        if (parametros.size() == 3) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroRealceFreq(parametros[0], parametros[1], parametros[2]));
        }
        std::cerr << "Uso esperado: filtro realce_frec <freq_central> <ganho_db> [largura_faixa]" << std::endl;
        return nullptr;
    }

    if (nome == "eco") {
        if (parametros.size() != 2) {
            std::cerr << "Uso esperado: filtro eco <atraso_ms> <repeticao>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(
            new FiltroEco(parametros[0], parametros[1]));
    }

    if (nome == "estereo_mono") {
        if (!parametros.empty()) {
            std::cerr << "Uso esperado: filtro estereo_mono (sem parametros)" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(new FiltroEstereoMono());
    }

    if (nome == "ganho_canal") {
        if (parametros.size() != 2) {
            std::cerr << "Uso esperado: filtro ganho_canal <ganho_esquerdo_db> <ganho_direito_db>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(
            new FiltroGanhoCanal(parametros[0], parametros[1]));
    }

    if (nome == "normalizador") {
        if (parametros.empty()) {
            return std::unique_ptr<FiltroAudio>(new FiltroNormalizador());
        }
        if (parametros.size() == 1) {
            return std::unique_ptr<FiltroAudio>(new FiltroNormalizador(parametros[0]));
        }
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroNormalizador(parametros[0], parametros[1]));
        }
        std::cerr << "Uso esperado: filtro normalizador [alvo] [ganho_max_db]" << std::endl;
        return nullptr;
    }

    if (nome == "cortador") {
        if (parametros.size() == 1) {
            return std::unique_ptr<FiltroAudio>(new FiltroCortador(parametros[0]));
        }
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroCortador(parametros[0], parametros[1]));
        }
        std::cerr << "Uso esperado: filtro cortador <inicio_ms> [fim_ms]" << std::endl;
        return nullptr;
    }

    std::cerr << "Filtro desconhecido: " << nome << std::endl;
    return nullptr;
}

void ModoHeadless::exibir_resumo() const {
    std::cout << "Resumo: " << sucessos << " filtro(s) aplicado(s) com sucesso, "
              << falhas << " falha(s)." << std::endl;
}