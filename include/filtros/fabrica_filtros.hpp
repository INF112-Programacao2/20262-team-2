#ifndef FABRICA_FILTROS_HPP
#define FABRICA_FILTROS_HPP

#include <cstdint>
#include <memory>
#include <string>
#include "cadeia_filtros.hpp"
#include "filtro_audio.hpp"

//Fábrica de filtros: recebe o nome de um filtro e os numeros dos seus parâmetros e devolve o filtro pronto
//É o caminho de volta do get_tipo()/get_parametros(): quem salva uma cadeia (banco de dados) lê esses dois
//textos de cada filtro, e quem carrega (banco, modo headless, interface) usa a fábrica para recriar o filtro
//Tipos aceitos (os mesmos devolvidos por get_tipo()), com a ordem dos parâmetros igual à do construtor:
//  Volume(multiplicador)              Distorcao(drive, limite, reducao)       LimpaRuido(corte_grave, corte_agudo)
//  RealceFrequencia(freq, ganho_db[, largura])    Eco(atraso_ms, repeticao)   GanhoCanal(esquerdo_db, direito_db)
//  Normalizador(alvo, ganho_max_db)   EstereoMono()
//  Cortador(inicio_ms[, fim_ms])  (no texto de get_parametros(), fim_ms pode ser a palavra "fim" = até o final do áudio)
class FabricaFiltros {
    public:
        static constexpr uint32_t max_parametros = 4;

        //cria o filtro a partir do nome e de um vetor de números
        //lança std::invalid_argument se o tipo não existir, se a quantidade de números estiver errada
        //ou se algum valor for recusado pelo construtor do filtro
        static std::unique_ptr<FiltroAudio> criar(const std::string &tipo, const double *parametros, uint32_t quantidade);

        //cria o filtro a partir do nome e do texto de get_parametros(), ex.: "atraso_ms=300.000000,repeticao=0.400000"
        //só os números importam e a ordem deve ser a do construtor; aceita ponto ou vírgula como separador decimal
        //lança std::invalid_argument nos mesmos casos da outra versão, ou se o texto não tiver números válidos
        static std::unique_ptr<FiltroAudio> criar(const std::string &tipo, const std::string &parametros_texto);

};

#endif