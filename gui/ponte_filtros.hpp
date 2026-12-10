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

// Converte os filtros escolhidos na tela em objetos do núcleo de áudio.

// Mesmo limite de CadeiaFiltros::capacidade_max_filtros (constante privada do núcleo)
constexpr int LIMITE_FILTROS_CADEIA = 64;

/// Verifica se existe uma implementação do filtro no núcleo.
bool filtroDisponivel(TipoFiltro tipo);

/// Converte os dB da interface para o multiplicador usado por FiltroVolume.
double decibelsParaMultiplicador(int decibels);

/// Cadeia pronta, filtros ignorados e erro.
struct CadeiaMontada {
    // A CadeiaFiltros é dona dos filtros (unique_ptr): ao destruí-la, eles são liberados.
    std::unique_ptr<CadeiaFiltros> cadeia;
    QStringList ignorados;   // filtros da lista que ainda não existem no núcleo
    QString erro;            // preenchido se algo impediu a montagem
};

/// Monta a cadeia usando o índice do catálogo e os parâmetros de cada item.
CadeiaMontada montarCadeia(const QList<QVariantList> &itens);
