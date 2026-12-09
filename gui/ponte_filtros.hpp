#pragma once
/// @file
/// Ligação entre a tela e os filtros.
#include <memory>
#include <vector>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include "catalogo_filtros.hpp"
#include "cadeia_filtros.hpp"
#include "filtro_audio.hpp"

// Ponte entre a tela e o núcleo do projeto: transforma a lista de filtros da interface
// na CadeiaFiltros real (classes do grupo).

// Mesmo limite de CadeiaFiltros::capacidade_max_filtros (constante privada do núcleo)
constexpr int LIMITE_FILTROS_CADEIA = 64;

// true se já existe a classe do filtro no núcleo
/// O filtro existe no núcleo?
bool filtroDisponivel(TipoFiltro tipo);

// O FiltroVolume recebe um multiplicador (1.0 = sem mudança) e a tela usa dB
/// Converte dB em multiplicador.
double decibelsParaMultiplicador(int decibels);

/// Cadeia pronta, filtros ignorados e erro.
struct CadeiaMontada {
    // A CadeiaFiltros é dona dos filtros (unique_ptr): ao destruí-la, eles são liberados.
    std::unique_ptr<CadeiaFiltros> cadeia;
    QStringList ignorados;   // filtros da lista que ainda não existem no núcleo
    QString erro;            // preenchido se algo impediu a montagem
};

// Cada item é o que a lista da tela guarda: [índice no catálogo, valor1, valor2...]
/// Cria a cadeia a partir da lista da tela.
CadeiaMontada montarCadeia(const QList<QVariantList> &itens);
