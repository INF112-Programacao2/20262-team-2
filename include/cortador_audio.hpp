#ifndef CORTADOR_AUDIO_HPP
#define CORTADOR_AUDIO_HPP
#include "dados_audio.hpp"

//Ferramenta de edição de áudio: mantém apenas o trecho [inicio_ms, fim_ms) e descarta o resto
//Por alterar a estrutura/duração do áudio (e não apenas processar o sinal), é independente de FiltroAudio.
//o corte é feito em "frames" (uma amostra de cada canal), então nunca desalinha os canais do estéreo
class CortadorAudio {
    private:
        double inicio_ms; //onde o trecho mantido começa, em ms: >= 0
        double fim_ms;    //onde o trecho mantido termina, em ms: > inicio_ms, ou ate_o_fim

    public:
        static constexpr double ate_o_fim = -1.0; //valor especial: mantém tudo até o final do áudio

        //lança std::invalid_argument se inicio_ms < 0 ou se fim_ms <= inicio_ms (exceto ate_o_fim)
        explicit CortadorAudio(double inicio_ms, double fim_ms = ate_o_fim);
        ~CortadorAudio() = default;

        // Aplica o corte configurado diretamente sobre o DadosAudio
        // Lança std::out_of_range se o início estiver além da duração do áudio ou se o trecho ficar vazio
        void cortar(DadosAudio &audio) const;

        // Atalho estático para cortar em uma única linha (útil na CLI e na GUI)
        static void cortar(DadosAudio &audio, double inicio_ms, double fim_ms = ate_o_fim);

        double get_inicio_ms() const;
        double get_fim_ms() const;

};

#endif
