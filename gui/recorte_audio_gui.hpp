#pragma once
/// @file
/// Remoção de trechos do áudio.

#include "dados_audio.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

// Operação auxiliar da GUI: junta as amostras antes e depois do intervalo.
// Nenhuma mudança é feita nos algoritmos dos filtros ou no núcleo.
namespace RecorteAudioGui {

/// Remove um trecho (em ms) e junta o restante.
inline void removerIntervalo(DadosAudio &audio, double inicioMs, double fimMs) {
    const uint32_t canais = audio.get_num_canais();
    const uint32_t taxa = audio.get_sample_rate();
    const uint32_t quantidade = audio.get_num_amostras();
    const int16_t *origem = audio.get_amostras();
    if (!origem || canais == 0 || taxa == 0 || quantidade == 0 || quantidade % canais != 0)
        throw std::invalid_argument("Recorte: WAV sem amostras ou com canais inválidos.");
    if (!std::isfinite(inicioMs) || !std::isfinite(fimMs) ||
        inicioMs < 0.0 || fimMs <= inicioMs)
        throw std::invalid_argument("Recorte: selecione um intervalo válido.");

    const uint64_t totalFrames = quantidade / canais;
    const auto framePara = [taxa, totalFrames](double ms) -> uint64_t {
        const double posicao = ms * static_cast<double>(taxa) / 1000.0;
        if (posicao >= static_cast<double>(totalFrames)) return totalFrames;
        return static_cast<uint64_t>(std::llround(posicao));
    };
    const uint64_t primeiro = framePara(inicioMs);
    const uint64_t ultimo = framePara(fimMs);
    if (primeiro >= ultimo)
        throw std::invalid_argument("Recorte: intervalo menor que um quadro de áudio.");
    if (primeiro == 0 && ultimo == totalFrames)
        throw std::invalid_argument("Recorte: não é possível remover o áudio inteiro.");

    // Mantém a intercalacao de canais (L R L R...) e atualiza o cabeçalho pelo TAD.
    const uint32_t novasAmostras = static_cast<uint32_t>(
        (totalFrames - (ultimo - primeiro)) * canais);
    auto destino = std::make_unique<int16_t[]>(novasAmostras);
    const uint64_t antes = primeiro * canais;
    const uint64_t depois = ultimo * canais;
    std::copy(origem, origem + antes, destino.get());
    std::copy(origem + depois, origem + quantidade, destino.get() + antes);
    audio.substituir_amostras(std::move(destino), novasAmostras);
}

} // namespace RecorteAudioGui
