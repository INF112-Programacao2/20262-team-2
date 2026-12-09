#pragma once
/// @file
/// Catálogo de filtros da interface.
#include <QString>
#include <QVector>

// Catálogo dos filtros que a interface oferece (nome + parâmetros ajustáveis).
// É só a descrição para a tela: os filtros de verdade (FiltroAudio) ficam no núcleo do projeto
// e são criados em ponte_filtros.cpp.

// Identifica cada filtro da tela (usado para ligar ao filtro real do núcleo)
/// Filtros disponíveis na tela.
enum class TipoFiltro {
    Volume,
    Distorcao,
    Eco,
    ReforcoFrequencia,
    LimpezaFala,
    GanhoPorCanal,
    NormalizacaoVolume,
    EstereoParaMono,
};

/// Parâmetro: nome, faixa, padrão e unidade.
struct ParametroDef {
    QString nome;
    int min;
    int max;
    int padrao;
    QString unidade;
};

/// Filtro e seus parâmetros.
struct FiltroDef {
    QString nome;
    TipoFiltro tipo;
    QVector<ParametroDef> parametros;   // no máximo 2 (a tela tem 2 sliders)
};

/// Lista de filtros da tela.
inline const QVector<FiltroDef> &catalogoFiltros() {
    static const QVector<FiltroDef> filtros = {
        {"Ganho de volume", TipoFiltro::Volume,
            {{"Ganho", -20, 20, 0, " dB"}}},
        {"Distorção", TipoFiltro::Distorcao,
            {{"Intensidade", 0, 100, 30, " %"}, {"Limite", 10, 100, 80, " %"}}},
        {"Eco / Delay", TipoFiltro::Eco,
            {{"Atraso", 1, 2000, 300, " ms"}, {"Repetição", 0, 95, 40, " %"}}},
        {"Reforço de frequência (perda auditiva)", TipoFiltro::ReforcoFrequencia,
            {{"Frequência central", 250, 8000, 2000, " Hz"}, {"Ganho", -24, 24, 6, " dB"}}},
        // Faixas separadas garantem corte grave menor que corte agudo.
        {"Limpeza de fala", TipoFiltro::LimpezaFala,
            {{"Corte grave", 100, 1000, 300, " Hz"}, {"Corte agudo", 1200, 6000, 3400, " Hz"}}},
        {"Ganho por canal (estéreo)", TipoFiltro::GanhoPorCanal,
            {{"Canal esquerdo", -24, 24, 0, " dB"}, {"Canal direito", -24, 24, 0, " dB"}}},
        {"Normalização de volume", TipoFiltro::NormalizacaoVolume,
            {{"Pico-alvo", 1, 100, 90, " %"}, {"Ganho máximo", 0, 40, 30, " dB"}}},
        {"Estéreo para mono (mescla canais)", TipoFiltro::EstereoParaMono, {}},
    };
    return filtros;
}
