#include "filtro_cortador.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

//construtor
FiltroCortador::FiltroCortador(double inicio_ms, double fim_ms)
    : inicio_ms(inicio_ms), fim_ms(fim_ms) {

    if (!(inicio_ms >= 0.0))
        throw std::invalid_argument("FiltroCortador: o inicio do corte nao pode ser negativo");
    if (fim_ms != ate_o_fim && !(fim_ms > inicio_ms))
        throw std::invalid_argument("FiltroCortador: o fim do corte deve ser maior que o inicio");
}

double FiltroCortador::get_inicio_ms() const {
    return inicio_ms;
}

double FiltroCortador::get_fim_ms() const {
    return fim_ms;
}

std::string FiltroCortador::get_tipo() const {
    return "Cortador";
}

std::string FiltroCortador::get_parametros() const {
    std::string fim = (fim_ms == ate_o_fim) ? "fim" : std::to_string(fim_ms);
    return "inicio_ms=" + std::to_string(inicio_ms) + ",fim_ms=" + fim;
}

void FiltroCortador::processar(DadosAudio &audio) {
    const int16_t *amostras = audio.get_audio();
    uint32_t total_amostras = audio.get_num_amostras(); //canais intercalados (L R L R...)
    uint32_t canais = audio.get_num_canais();
    double fs = static_cast<double>(audio.get_sample_rate());

    if (amostras == nullptr || total_amostras == 0 || canais == 0 || fs <= 0.0)
        throw std::out_of_range("FiltroCortador: nao ha audio para cortar");

    //converte milissegundos em frames (uma amostra de cada canal)
    uint64_t total_frames = total_amostras / canais;
    uint64_t frame_inicio = static_cast<uint64_t>(std::llround(inicio_ms * fs / 1000.0));
    uint64_t frame_fim = total_frames; //por padrão vai até o final
    if (fim_ms != ate_o_fim) {
        frame_fim = static_cast<uint64_t>(std::llround(fim_ms * fs / 1000.0));
        frame_fim = std::min(frame_fim, total_frames); //fim além da duração: corta só até o final
    }

    if (frame_inicio >= total_frames)
        throw std::out_of_range("FiltroCortador: o inicio do corte esta alem da duracao do audio");
    if (frame_fim <= frame_inicio)
        throw std::out_of_range("FiltroCortador: o trecho selecionado ficou vazio");

    //copia só o trecho escolhido para um vetor novo, sob medida
    uint64_t novas_amostras = (frame_fim - frame_inicio) * canais;
    std::unique_ptr<int16_t[]> novo = std::make_unique<int16_t[]>(static_cast<size_t>(novas_amostras));
    std::copy(amostras + frame_inicio * canais, amostras + frame_fim * canais, novo.get());

    //troca o vetor (o antigo é liberado) e atualiza dataSize/tamanho do arquivo no cabeçalho
    audio.substituir_amostras(std::move(novo), static_cast<uint32_t>(novas_amostras));
}
