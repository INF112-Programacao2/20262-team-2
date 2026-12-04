#include "fabrica_filtros.hpp"
#include "filtro_distorcao.hpp"
#include "filtro_eco.hpp"
#include "filtro_estereo_mono.hpp"
#include "filtro_ganho_canal.hpp"
#include "filtro_limpa_ruido.hpp"
#include "filtro_normalizador_volume.hpp"
#include "filtro_realce_freq.hpp"
#include "filtro_volume.hpp"
#include "cortador_audio.hpp"                    
#include <stdexcept>




// Adapta CortadorAudio (independente de FiltroAudio) para entrar na CadeiaFiltros, como a cadeia so aceita objetos que herdam de FiltroAudio 
//é preciso ajustar o cortador para parecer um filtro, seguindo a herança, e ajustando os metodos mas mantendo a funcionalidade e atributos da classe cortador
class AdaptadorCortador : public FiltroAudio {
public:
    explicit AdaptadorCortador(double inicio_ms, double fim_ms = CortadorAudio::ate_o_fim)
        : cortador(inicio_ms, fim_ms) {}

    void processar(DadosAudio &audio) override {
        cortador.cortar(audio);
    }

    std::string get_tipo() const override {
        return "Cortador";
    }

    std::string get_parametros() const override {
        std::string fim = (cortador.get_fim_ms() == CortadorAudio::ate_o_fim)
                              ? "fim"
                              : std::to_string(cortador.get_fim_ms());
        return "inicio_ms=" + std::to_string(cortador.get_inicio_ms()) + ",fim_ms=" + fim;
    }

private:
    CortadorAudio cortador;
};

//confere se o filtro recebeu a quantidade certa de números
static void exigir(const std::string &tipo, uint32_t quantidade, uint32_t esperado) {
    if (quantidade != esperado)
        throw std::invalid_argument("FabricaFiltros: o filtro " + tipo + " espera " + std::to_string(esperado) +
                                    " parametro(s), mas recebeu " + std::to_string(quantidade));
}

//converte um texto como "300.000000", "-6,5" ou "0.4" em número, lendo caractere por caractere
//aceita: espaços nas pontas, um sinal opcional, dígitos e, se quiser, um ponto ou uma vírgula seguido de mais dígitos
static double ler_decimal(const std::string &texto) {
    size_t i = 0;
    const size_t n = texto.size();

    while (i < n && texto[i] == ' ')
        i++; //espaços no começo

    bool negativo = false;
    if (i < n && (texto[i] == '-' || texto[i] == '+')) {
        negativo = (texto[i] == '-'); //se for negativo fica true
        i++;
    }

    double numero = 0.0;      //todos os dígitos juntos, sem o separador: "2500.50" vira 250050
    double divisor = 1.0;     //10 elevado ao número de casas decimais: "2500.50" tem 2 casas, então 100
    uint32_t digitos = 0;
    bool viu_separador = false;
    for (; i < n; i++) {
        char c = texto[i];
        if (c >= '0' && c <= '9') {
            numero = numero * 10.0 + (c - '0');
            digitos++;
            if (viu_separador)
                divisor *= 10.0;
        } else if ((c == '.' || c == ',') && !viu_separador) {
            viu_separador = true;
        } else {
            break; //qualquer outra coisa (letra, segundo separador...) termina a leitura
        }
    }

    while (i < n && texto[i] == ' ')
        i++; //espaços no fim

    //precisa ter pelo menos um dígito, ter lido o texto inteiro e não passar de 15 dígitos (limite em que o double é exato)
    if (digitos == 0 || digitos > 15 || i != n)
        throw std::invalid_argument("FabricaFiltros: parametro invalido: \"" + texto + "\"");

    double valor = numero / divisor; //ex.: 250050 / 100 = 2500,5
    return negativo ? -valor : valor;
}


//true se o texto for a palavra "fim" (aceita espaços nas pontas)
//é como o FiltroCortador escreve, em get_parametros(), o "até o final do áudio" (fim_ms=fim)
static bool e_a_palavra_fim(const std::string &texto) {
    size_t ini = 0;
    size_t fim = texto.size();
    while (ini < fim && texto[ini] == ' ')
        ini++;
    while (fim > ini && texto[fim - 1] == ' ')
        fim--;
    return texto.compare(ini, fim - ini, "fim") == 0;
}

static bool e_letra(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

//lê um texto no formato "chave=valor,chave=valor" e guarda só os valores, na ordem em que aparecem
//o valor de cada chave vai até a próxima vírgula que seja seguida de uma letra (começo da chave seguinte),
//então "atraso_ms=300,5,repeticao=0,4" (com vírgula decimal) também é lido corretamente
static uint32_t ler_numeros(const std::string &texto, double *saida, uint32_t maximo,bool aceita_fim) {
    uint32_t quantidade = 0;
    size_t pos = 0;

    while (true) {
        size_t igual = texto.find('=', pos);
        if (igual == std::string::npos)
            break;

        size_t inicio = igual + 1;
        size_t fim = inicio;
        while (fim < texto.size()) {
            if (texto[fim] == ',' && fim + 1 < texto.size() && e_letra(texto[fim + 1]))
                break;
            fim++;
        }

        if (quantidade >= maximo)
            throw std::invalid_argument("FabricaFiltros: parametros demais");
        
        std::string valor_texto = texto.substr(inicio, fim - inicio);
        if (aceita_fim && e_a_palavra_fim(valor_texto))
            saida[quantidade++] = CortadorAudio::ate_o_fim;
        else
            saida[quantidade++] = ler_decimal(valor_texto);
        pos = fim;
        
    }
    return quantidade;
}

std::unique_ptr<FiltroAudio> FabricaFiltros::criar(const std::string &tipo, const double *p, uint32_t n) {
    if (tipo == "Volume") {
        exigir(tipo, n, 1);
        return std::unique_ptr<FiltroAudio>(new FiltroVolume(p[0]));
    }
    if (tipo == "Distorcao") {
        exigir(tipo, n, 3);
        return std::unique_ptr<FiltroAudio>(new FiltroDistorcao(p[0], p[1], p[2]));
    }
    if (tipo == "LimpaRuido") {
        exigir(tipo, n, 2);
        return std::unique_ptr<FiltroAudio>(new FiltroLimpaRuido(p[0], p[1]));
    }
    if (tipo == "RealceFrequencia") {
        if (n == 2)
            return std::unique_ptr<FiltroAudio>(new FiltroRealceFreq(p[0], p[1]));
        exigir(tipo, n, 3);
        return std::unique_ptr<FiltroAudio>(new FiltroRealceFreq(p[0], p[1], p[2]));
    }
    if (tipo == "Eco") {
        exigir(tipo, n, 2);
        return std::unique_ptr<FiltroAudio>(new FiltroEco(p[0], p[1]));
    }
    if (tipo == "GanhoCanal") {
        exigir(tipo, n, 2);
        return std::unique_ptr<FiltroAudio>(new FiltroGanhoCanal(p[0], p[1]));
    }
    if (tipo == "Normalizador") {
        exigir(tipo, n, 2);
        return std::unique_ptr<FiltroAudio>(new FiltroNormalizador(p[0], p[1]));
    }
    if (tipo == "EstereoMono") {
        exigir(tipo, n, 0);
        return std::unique_ptr<FiltroAudio>(new FiltroEstereoMono());
    }
    if (tipo == "Cortador") {
    if (n == 1)   // só o início: corta até o final do áudio
        return std::unique_ptr<FiltroAudio>(new AdaptadorCortador(p[0])); //aqui usamos o adaptador pra poder colocar o cortador na cadeia
    exigir(tipo, n, 2);
    return std::unique_ptr<FiltroAudio>(new AdaptadorCortador(p[0], p[1]));
}
    throw std::invalid_argument("FabricaFiltros: filtro desconhecido: " + tipo);
}

std::unique_ptr<FiltroAudio> FabricaFiltros::criar(const std::string &tipo, const std::string &parametros_texto) {
    double valores[max_parametros];
    uint32_t quantidade = ler_numeros(parametros_texto, valores, max_parametros, tipo == "Cortador");
    return criar(tipo, valores, quantidade);
}
