#ifndef MODO_HEADLESS_HPP
#define MODO_HEADLESS_HPP

#include <memory>
#include <string>
#include <vector>

#include "include/dados_audio.hpp"
#include "include/filtros/cadeia_filtros.hpp"
#include "include/filtros/filtro_audio.hpp"

class CadeiaExecucao : public CadeiaFiltros {
public:
    std::string get_tipo() const override {
        return "cadeia_headless";
    }

    std::string get_parametros() const override {
        return "";
    }
};

class ModoHeadless {
public:
    ModoHeadless(const std::string &caminho_script);

    // Executa o script. Retorna true se nao houve nenhuma falha.
    bool executar();

private:
    std::string caminho_script;
    int sucessos;
    int falhas;

    std::unique_ptr<DadosAudio> audio_atual;
    CadeiaExecucao cadeia;
    std::vector<std::string> nomes_filtros;

    bool interpretar_linha(const std::string &linha, int num_linha);

    std::unique_ptr<FiltroAudio> criar_filtro(const std::string &nome,
                                              const std::vector<double> &parametros);

    void exibir_resumo() const;
};

#endif