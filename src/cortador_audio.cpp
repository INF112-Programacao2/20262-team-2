#include "cortador_audio.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

CortadorAudio::CortadorAudio(double inicio_ms, double fim_ms)
    : inicio_ms(inicio_ms), fim_ms(fim_ms) {

    if (!std::isfinite(inicio_ms) || inicio_ms < 0.0) {
        throw std::invalid_argument("CortadorAudio: o inicio do corte deve ser um numero finito >= 0");
    }
    if (fim_ms != ate_o_fim && (!std::isfinite(fim_ms) || fim_ms <= inicio_ms)) {
        throw std::invalid_argument("CortadorAudio: o fim do corte deve ser um numero finito maior que o inicio");
    }
}


double CortadorAudio::get_inicio_ms() const {
    return inicio_ms;
}

double CortadorAudio::get_fim_ms() const {
    return fim_ms;
}

void CortadorAudio::cortar(DadosAudio &audio) const {
    const int16_t *amostras = audio.get_amostras();
    const uint32_t total_amostras = audio.get_num_amostras(); // canais intercalados (L R L R...)
    const uint32_t canais = audio.get_num_canais();
    const double fs = static_cast<double>(audio.get_sample_rate());

    if (amostras == nullptr || total_amostras == 0 || canais == 0 || fs <= 0.0) {
        throw std::out_of_range("CortadorAudio: nao ha audio para cortar");
    }

    //converte milissegundos em frames (uma amostra de cada canal)
    const uint64_t total_frames = total_amostras / canais;
    const double pos_inicio = inicio_ms * fs / 1000.0;

    if (pos_inicio >= static_cast<double>(total_frames)) {
        throw std::out_of_range("CortadorAudio: o inicio do corte esta alem da duracao do audio");
    }

    const uint64_t frame_inicio = static_cast<uint64_t>(pos_inicio);
    uint64_t frame_fim = total_frames;

    if (fim_ms != ate_o_fim) {
        const double pos_fim = fim_ms * fs / 1000.0;
        if (pos_fim < static_cast<double>(total_frames)) {
            frame_fim = static_cast<uint64_t>(pos_fim);
        
        // se sobrou parte fracionaria, avanca 1 frame para nao cortar antes da hora
            if (pos_fim > static_cast<double>(frame_fim)) {
                frame_fim++;
            }
            if (frame_fim > total_frames) {
                frame_fim = total_frames;
           }
        }
    }

    if (frame_fim <= frame_inicio && frame_inicio < total_frames) {
        frame_fim = frame_inicio + 1;
    }
    
    if (frame_fim <= frame_inicio) {
        throw std::out_of_range("CortadorAudio: o trecho selecionado ficou vazio");
    }

    //copia só o trecho escolhido para um vetor novo, sob medida
    const uint64_t novas_amostras = (frame_fim - frame_inicio) * canais;
    auto novo = std::make_unique<int16_t[]>(static_cast<std::size_t>(novas_amostras));
    std::copy(amostras + frame_inicio * canais, amostras + frame_fim * canais, novo.get());

    //troca o vetor (o antigo é liberado) e atualiza dataSize/tamanho do arquivo no cabeçalho
    audio.substituir_amostras(std::move(novo), static_cast<uint32_t>(novas_amostras));
}

    void CortadorAudio::cortar(DadosAudio &audio, double inicio_ms, double fim_ms) {
        CortadorAudio cortador(inicio_ms, fim_ms);
        cortador.cortar(audio);
}
