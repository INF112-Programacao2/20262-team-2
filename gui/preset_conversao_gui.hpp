#pragma once
/// @file
/// Adapta os parâmetros dos filtros salvos aos controles da interface.
#include "filtro_audio.hpp"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace PresetConversaoGui {

/// Filtro com os valores dos controles.
struct FiltroVisual {
    std::string tipo;
    std::vector<int> parametros;
};

/// Lê o texto "chave=valor,...".
inline std::map<std::string, double> lerParametros(const std::string &texto) {
    std::map<std::string, double> resultado;
    if (texto.empty()) return resultado;
    size_t inicio = 0;
    while (inicio < texto.size()) {
        const size_t fim = texto.find(',', inicio);
        const std::string entrada = texto.substr(inicio, fim == std::string::npos ? fim : fim - inicio);
        const size_t igual = entrada.find('=');
        if (igual == std::string::npos || igual == 0 || igual + 1 >= entrada.size())
            throw std::invalid_argument("Preset com parametros invalidos.");
        const std::string chave = entrada.substr(0, igual);
        const std::string valor = entrada.substr(igual + 1);
        size_t consumidos = 0;
        const double numero = std::stod(valor, &consumidos);
        if (consumidos != valor.size() || !std::isfinite(numero) || !resultado.emplace(chave, numero).second)
            throw std::invalid_argument("Preset com parametros invalidos.");
        if (fim == std::string::npos) break;
        inicio = fim + 1;
    }
    return resultado;
}

/// Busca um parâmetro obrigatório.
inline double exigir(const std::map<std::string, double> &p, const std::string &nome) {
    auto it = p.find(nome);
    if (it == p.end()) throw std::invalid_argument("Preset sem parametro: " + nome);
    return it->second;
}

/// Aceita somente valores que possam ser representados pelos controles inteiros.
inline int inteiroExato(double valor) {
    if (!std::isfinite(valor) || std::abs(valor) > 1000000.0)
        throw std::invalid_argument("Parametro do preset fora do intervalo da interface.");
    const double arredondado = std::round(valor);
    if (std::abs(valor - arredondado) > 0.0001)
        throw std::invalid_argument("Preset tem valores decimais que os controles da interface nao suportam.");
    return static_cast<int>(arredondado);
}

/// Converte um filtro em valores de controles da GUI.
/// Rejeita tipos e parâmetros que a interface não consegue representar.
inline FiltroVisual converter(const FiltroAudio &filtro) {
    const std::string tipo = filtro.get_tipo();
    const auto p = lerParametros(filtro.get_parametros());
    FiltroVisual visual{tipo, {}};
    if (tipo == "Volume") {
        if (p.size() != 1) throw std::invalid_argument("Parametros do Volume inesperados.");
        const double multiplicador = exigir(p, "multiplicador");
        if (!(multiplicador > 0.0)) throw std::invalid_argument("Volume zero nao e representavel no slider.");
        const int db = inteiroExato(20.0 * std::log10(multiplicador));
        if (std::abs(std::pow(10.0, db / 20.0) - multiplicador) > 0.00002 * std::max(1.0, multiplicador))
            throw std::invalid_argument("Volume nao e representavel com exatidao.");
        visual.parametros = {db};
    } else if (tipo == "Distorcao") {
        if (p.size() != 3 || std::abs(exigir(p, "reducao") - 0.8) > 0.00001)
            throw std::invalid_argument("Distorcao usa reducao de saida nao suportada pela GUI.");
        visual.parametros = {inteiroExato((exigir(p, "drive") - 1.0) * 25.0),
                            inteiroExato(exigir(p, "limite") * 100.0)};
    } else if (tipo == "Eco") {
        if (p.size() != 2) throw std::invalid_argument("Parametros do Eco inesperados.");
        visual.parametros = {inteiroExato(exigir(p, "atraso_ms")),
                            inteiroExato(exigir(p, "repeticao") * 100.0)};
    } else if (tipo == "GanhoCanal") {
        if (p.size() != 2) throw std::invalid_argument("Parametros de GanhoCanal inesperados.");
        visual.parametros = {inteiroExato(exigir(p, "ganho_esquerdo_db")),
                            inteiroExato(exigir(p, "ganho_direito_db"))};
    } else if (tipo == "RealceFrequencia") {
        if (p.size() != 3 || std::abs(exigir(p, "largura") - 1.0) > 0.00001)
            throw std::invalid_argument("Realce usa largura de faixa nao suportada pela GUI.");
        visual.parametros = {inteiroExato(exigir(p, "frequencia")),
                            inteiroExato(exigir(p, "ganho_db"))};
    } else if (tipo == "LimpaRuido") {
        if (p.size() != 2) throw std::invalid_argument("Parametros de LimpaRuido inesperados.");
        visual.parametros = {inteiroExato(exigir(p, "corte_grave")),
                            inteiroExato(exigir(p, "corte_agudo"))};
    } else if (tipo == "Normalizador") {
        if (p.size() != 2) throw std::invalid_argument("Parametros de Normalizador inesperados.");
        visual.parametros = {inteiroExato(exigir(p, "alvo") * 100.0),
                            inteiroExato(exigir(p, "ganho_max_db"))};
    } else if (tipo == "EstereoMono") {
        if (!p.empty()) throw std::invalid_argument("EstereoMono tem parametros inesperados.");
    } else {
        throw std::invalid_argument("Filtro nao suportado pela interface: " + tipo);
    }
    return visual;
}
} // namespace PresetConversaoGui
