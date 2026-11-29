#include "filtro_realce_freq.hpp"
#include "funcoes_auxiliares.hpp"
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

//construtor
FiltroRealceFreq::FiltroRealceFreq(double frequencia_central, double ganho_db, double largura_faixa)
    : frequencia_central(frequencia_central), ganho_db(ganho_db), largura_faixa(largura_faixa) {

    if (!(frequencia_central > 0.0))
        throw std::invalid_argument("FiltroRealceFreq: frequencia central deve ser maior que 0 Hz");
    if (!(largura_faixa > 0.0))
        throw std::invalid_argument("FiltroRealceFreq: largura deve ser maior que 0");
    if (!(ganho_db >= -ganho_max_db && ganho_db <= ganho_max_db))
        throw std::invalid_argument("FiltroRealceFreq: ganho fora do intervalo permitido (-24 a +24 dB)");
}

//destrutor
FiltroRealceFreq::~FiltroRealceFreq() {
}

void FiltroRealceFreq::processar(DadosAudio &audio) {
    int16_t *amostras = audio.get_audio();
    uint32_t total_amostras = audio.get_num_amostras();
    uint32_t sample_rate = audio.get_sample_rate();
    uint16_t canais = audio.get_num_canais();

    if (amostras == nullptr || total_amostras == 0 || sample_rate == 0) {
        return;
    }
    if (canais == 0) {
        canais = 1;
    }

    double fs = static_cast<double>(sample_rate);
    double f0 = frequencia_central;
    if (f0 >= fs * 0.49) {
        f0 = fs * 0.49;
    }

    const double pi = std::acos(-1.0);
    double A = std::pow(10.0, ganho_db / 40.0);
    double w0 = 2.0 * pi * f0 / fs;
    double alpha = std::sin(w0) / (2.0 * largura_faixa);

    double b0 = 1.0 + alpha * A;
    double b1 = -2.0 * std::cos(w0);
    double b2 = 1.0 - alpha * A;
    double a0 = 1.0 + alpha / A;
    double a1 = -2.0 * std::cos(w0);
    double a2 = 1.0 - alpha / A;

    b0 /= a0;
    b1 /= a0;
    b2 /= a0;
    a1 /= a0;
    a2 /= a0;

    std::vector<double> x1(canais, 0.0);
    std::vector<double> x2(canais, 0.0);
    std::vector<double> y1(canais, 0.0);
    std::vector<double> y2(canais, 0.0);

    for (uint32_t i = 0; i < total_amostras; ++i) {
        uint16_t ch = static_cast<uint16_t>(i % canais);
        double x0 = static_cast<double>(amostras[i]);
        double y0 = b0 * x0 + b1 * x1[ch] + b2 * x2[ch] - a1 * y1[ch] - a2 * y2[ch];

        x2[ch] = x1[ch];
        x1[ch] = x0;
        y2[ch] = y1[ch];
        y1[ch] = y0;

        amostras[i] = clipping(y0);
    }
}

double FiltroRealceFreq::get_frequencia_central() const {
    return frequencia_central;
}

double FiltroRealceFreq::get_ganho_db() const {
    return ganho_db;
}

double FiltroRealceFreq::get_largura_faixa() const {
    return largura_faixa;
}