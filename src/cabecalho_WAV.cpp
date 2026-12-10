
// Inclui o arquivo de cabeçalho que contém a declaração da classe CabecalhoWav.
#include "cabecalho_WAV.hpp"

// Biblioteca que fornece funções para manipular blocos de memória.
// Neste código, é utilizada para copiar e comparar os identificadores do WAV.
#include <cstring>

// Biblioteca que fornece classes de exceções para informar erros
// quando algum valor recebido é inválido.
#include <stdexcept>

// Construtor da classe CabecalhoWav.
// É executado quando um objeto dessa classe é criado.
//
// Já inicializa o cabeçalho com uma configuração padrão:
// - Formato PCM.
// - 16 bits por amostra.
// - 2 canais (estéreo).
// - Taxa de amostragem de 44100 Hz.
// - Nenhuma amostra de áudio armazenada inicialmente.
//
// A lista de inicialização atribui os valores iniciais aos atributos.
CabecalhoWav::CabecalhoWav()
    : tamanho_arquivo(36), fmtSize(16), formato_audio(1),
      num_de_canais(2), sampleRate(44100), byteRate(176400),
      blockAlign(4), bitsPerSample(16), dataSize(0) {

    // Copia os quatro caracteres "RIFF" para o identificador do arquivo.
    // Esse identificador indica que o arquivo utiliza a estrutura RIFF,
    // na qual o formato WAV é baseado.
    // std::memcpy copia uma quantidade específica de bytes de uma região
    // de memória para outra.
    std::memcpy(riffID, "RIFF", 4);

    // Define o identificador "WAVE", indicando que o conteúdo
    // do arquivo corresponde ao formato de áudio WAV.
    std::memcpy(waveID, "WAVE", 4);

    // Define o identificador "fmt ", que marca o início do bloco
    // responsável pelas informações de formato do áudio.
    std::memcpy(fmtID, "fmt ", 4);

    // Define o identificador "data", que marca o bloco onde ficam
    // armazenadas as amostras de áudio.
    std::memcpy(dataID, "data", 4);
}


// Destrutor da classe.
// É executado quando o objeto CabecalhoWav é destruído.
// Como a classe não possui memória dinâmica que precise ser liberada,
// não é necessário realizar nenhuma operação aqui.
CabecalhoWav::~CabecalhoWav() {
}

// Método responsável por recalcular os campos do cabeçalho
// que dependem de outras informações do áudio.
// Isso é necessário porque, quando alteramos a quantidade de canais,
// a taxa de amostragem, a quantidade de bits ou o tamanho dos dados,
// outros campos também precisam ser atualizados.
void CabecalhoWav::recalcular_derivados() {

    // Calcula o blockAlign, que representa a quantidade de bytes
    // necessária para armazenar um frame completo de áudio.
    // Fórmula:
    // quantidade de canais * bytes por amostra.
    // bitsPerSample / 8 converte a quantidade de bits em bytes.
    // static_cast<uint16_t> converte o resultado para o tipo do atributo.
    blockAlign = static_cast<uint16_t>(num_de_canais * (bitsPerSample / 8));

    // Calcula o byteRate, que representa a quantidade de bytes
    // reproduzidos por segundo.
    // Fórmula: taxa de amostragem * blockAlign.
    // Exemplo: 44100 * 4 = 176400 bytes por segundo.
    byteRate = sampleRate * blockAlign;

    // Calcula o tamanho total informado no campo RIFF do arquivo.
    // Os 36 bytes representam os demais campos do cabeçalho WAV
    // utilizado neste projeto.
    // dataSize representa o tamanho dos dados de áudio.
    tamanho_arquivo = 36 + dataSize;
}

// Método que verifica se o cabeçalho possui os identificadores
// obrigatórios de um arquivo WAV e o tamanho esperado do bloco fmt.
// Retorna true se todas as condições forem verdadeiras.
// Retorna false se alguma delas não for atendida.
// O const no final indica que o método não modifica o objeto.
bool CabecalhoWav::e_valido() const {

    // std::memcmp compara uma quantidade específica de bytes
    // de duas regiões de memória.
    // Quando o resultado é 0, significa que os conteúdos são iguais.
    // São verificadas as seguintes condições:
    // - riffID deve ser "RIFF".
    // - waveID deve ser "WAVE".
    // - fmtID deve ser "fmt ".
    // - dataID deve ser "data".
    // - fmtSize deve ser igual a 16.
    // O operador && exige que todas as condições sejam verdadeiras.
    return std::memcmp(riffID, "RIFF", 4) == 0 &&
           std::memcmp(waveID, "WAVE", 4) == 0 &&
           std::memcmp(fmtID, "fmt ", 4) == 0 &&
           std::memcmp(dataID, "data", 4) == 0 &&
           fmtSize == 16;
}

// Método que verifica se o formato do áudio é suportado pelo projeto.
// Neste caso, o projeto trabalha com áudio PCM de 16 bits.
// Retorna true se todas as condições forem atendidas.
bool CabecalhoWav::e_suportado() const {

    // Verifica se:
    // - formato_audio == 1: o áudio utiliza codificação PCM.
    // - bitsPerSample == 16: cada amostra possui 16 bits.
    // - sampleRate > 0: a taxa de amostragem é válida.
    // - num_de_canais >= 1: existe pelo menos um canal.
    // - blockAlign corresponde à quantidade de canais multiplicada
    //   pela quantidade de bytes de cada amostra.
    // Todas as condições precisam ser verdadeiras para o formato
    // ser considerado suportado.
    return formato_audio == 1 &&
           bitsPerSample == 16 &&
           sampleRate > 0 &&
           num_de_canais >= 1 &&
           blockAlign == num_de_canais * (bitsPerSample / 8);
}

// Retorna a quantidade de canais do áudio.
// Exemplo: 1 para mono e 2 para estéreo.
uint16_t CabecalhoWav::get_num_de_canais() const {
    return num_de_canais;
}

// Retorna a taxa de amostragem do áudio, em Hz.
// Exemplo: 44100 Hz.
uint32_t CabecalhoWav::get_sample_rate() const {
    return sampleRate;
}


// Retorna a quantidade de bits utilizada para representar cada amostra.
// Exemplo: 16 bits.
uint16_t CabecalhoWav::get_bits_per_sample() const {
    return bitsPerSample;
}


// Retorna o tamanho do bloco de dados de áudio, em bytes.
// Esse valor corresponde ao campo dataSize (subchunk2_size).
uint32_t CabecalhoWav::get_subchunk2_size() const {
    return dataSize;
}


// Retorna o formato de codificação do áudio.
// O valor 1 representa o formato PCM.
uint16_t CabecalhoWav::get_audio_format() const {
    return formato_audio;
}


// Retorna o blockAlign, que representa a quantidade de bytes
// de um frame completo de áudio.
uint16_t CabecalhoWav::get_block_align() const {
    return blockAlign;
}


// Retorna o byteRate, que representa a quantidade de bytes
// reproduzidos por segundo.
uint32_t CabecalhoWav::get_byte_rate() const {
    return byteRate;
}


// Retorna o tamanho do arquivo informado pelo campo RIFF,
// desconsiderando os primeiros 8 bytes do arquivo.
uint32_t CabecalhoWav::get_tamanho_arquivo() const {
    return tamanho_arquivo;
}

// Modifica a quantidade de canais do áudio.
// Recebe a nova quantidade de canais e verifica se ela é válida.
// Não pode ser menor que 1.
void CabecalhoWav::set_num_de_canais(uint16_t canais) {

    // Verifica se a quantidade de canais é inválida.
    if (canais < 1) {

        // Lança uma exceção caso não exista pelo menos um canal.
        throw std::invalid_argument("CabecalhoWav: o numero de canais deve ser pelo menos 1");
    }

    // Atualiza a quantidade de canais.
    num_de_canais = canais;

    // Recalcula os campos que dependem da quantidade de canais,
    // como blockAlign e byteRate.
    recalcular_derivados();
}


// Modifica a taxa de amostragem do áudio.
// Recebe a nova taxa em Hz.
void CabecalhoWav::set_sample_rate(uint32_t sr) {

    // Verifica se a taxa de amostragem é igual a zero.
    // Uma taxa de amostragem válida precisa ser maior que zero.
    if (sr == 0) {

        // Lança uma exceção caso o valor seja inválido.
        throw std::invalid_argument("CabecalhoWav: a taxa de amostragem deve ser maior que 0 Hz");
    }

    // Atualiza a taxa de amostragem.
    sampleRate = sr;

    // Recalcula os campos dependentes, principalmente o byteRate.
    recalcular_derivados();
}


// Modifica o tamanho do bloco de dados do áudio, em bytes.
// Recebe o novo tamanho e atualiza o campo dataSize.
void CabecalhoWav::set_subchunk2_size(uint32_t size) {

    // Atualiza o tamanho dos dados de áudio.
    dataSize = size;

    // Recalcula o tamanho total do arquivo informado no cabeçalho.
    recalcular_derivados();
}

// Método que permite configurar as principais propriedades do áudio
// de uma só vez.
// Recebe:
// - formato: formato de codificação do áudio (1 representa PCM).
// - canais: quantidade de canais.
// - sr: taxa de amostragem em Hz.
// - bits: quantidade de bits por amostra.
// Depois de atualizar os atributos, recalcula os campos derivados
// para manter as informações do cabeçalho consistentes.
void CabecalhoWav::configurar_formato(
    uint16_t formato,
    uint16_t canais,
    uint32_t sr,
    uint16_t bits) {

    // Atualiza o formato de codificação do áudio.
    formato_audio = formato;

    // Atualiza a quantidade de canais.
    num_de_canais = canais;

    // Atualiza a taxa de amostragem.
    sampleRate = sr;

    // Atualiza a quantidade de bits por amostra.
    bitsPerSample = bits;

    // Recalcula os campos dependentes das propriedades alteradas.
    recalcular_derivados();
}
