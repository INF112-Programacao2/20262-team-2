// Inclui o arquivo de cabeçalho que contém a declaração da classe DadosAudio
#include "dados_audio.hpp"

// Biblioteca que permite consultar os valores máximos e mínimos
// que cada tipo numérico consegue armazenar
#include <limits> 

// Biblioteca que fornece classes de exceções utilizadas
// para informar erros durante a execução do programa
#include <stdexcept>   

// Biblioteca que fornece std::move, utilizado para transferir
// a propriedade de recursos, como ponteiros inteligentes
#include <utility> 

// Construtor da classe DadosAudio.
// É executado quando um objeto DadosAudio é criado.
// Recebe:
// - cabecalho: referência constante ao cabeçalho do arquivo WAV.
// - audio: ponteiro inteligente que possui o vetor de amostras.
// - num_amostras: quantidade total de amostras armazenadas.
// A lista de inicialização atribui os valores recebidos aos atributos.
// std::move transfere a propriedade do vetor recebido para o atributo audio,
// pois unique_ptr não permite que dois objetos sejam proprietários
// do mesmo recurso
DadosAudio::DadosAudio(const CabecalhoWav &cabecalho,
    std::unique_ptr<int16_t[]> audio, uint32_t num_amostras) 
    : cabecalho(cabecalho), audio(std::move(audio)), num_amostras(num_amostras){
    
    // Verifica se o ponteiro do vetor é nulo, mas a quantidade de amostras
    // informada é maior que zero.
    // Isso indicaria uma inconsistência: foi informado que existem amostras,
    // mas não existe um vetor para armazená-las    
    if(this->audio == nullptr && num_amostras > 0){
        // Lança uma exceção indicando que o argumento recebido é inválido
        throw std::invalid_argument("DadosAudio: vetor de amostras nulo, mas num_amostras > 0");
    }

    // Calcula o tamanho total do vetor de áudio em bytes.
    // num_amostras representa a quantidade de elementos.
    // sizeof(int16_t) retorna o tamanho de cada elemento em bytes (2 bytes).
    // static_cast<uint64_t> converte a quantidade para um inteiro
    // de 64 bits, evitando problemas de overflow durante a multiplicação
    uint64_t bytes = static_cast<uint64_t>(num_amostras) * sizeof(int16_t);


    // Verifica se o tamanho dos dados ultrapassa o limite permitido
    // pelo campo de tamanho do formato WAV.
    // std::numeric_limits<uint32_t>::max() retorna o maior valor
    // que um inteiro sem sinal de 32 bits consegue armazenar.
    // O valor 36 representa o tamanho dos demais campos do cabeçalho WAV
    // utilizado neste formato
    if(bytes > std::numeric_limits<uint32_t>::max() - 36){
        // Lança uma exceção caso o áudio seja grande demais
        // para ser representado corretamente pelo formato WAV
        throw std::length_error("DadosAudio: audio é grande demais para o formato WAV (limite de 4 GB)");
    }
    // Atualiza o campo subchunk2_size do cabeçalho WAV.
    // Esse campo informa o tamanho, em bytes, dos dados de áudio.
    // static_cast<uint32_t> converte o tamanho calculado para
    // o tipo utilizado pelo campo do cabeçalho.
    // Dessa forma, o tamanho informado no cabeçalho corresponde
    // ao tamanho real do vetor armazenado na memória
    this->cabecalho.set_subchunk2_size(static_cast<uint32_t>(bytes));
}

// Destrutor da classe.
// É chamado automaticamente quando um objeto DadosAudio é destruído.
// Não é necessário liberar manualmente a memória do vetor,
// pois o unique_ptr realiza essa liberação automaticamente
// quando o objeto deixa de existir
DadosAudio::~DadosAudio(){
}

// Retorna um ponteiro comum para o vetor de amostras de áudio.
// audio.get() obtém o endereço armazenado dentro do unique_ptr.
// O ponteiro retornado permite acessar os elementos do vetor
int16_t* DadosAudio::get_audio() { 
    return audio.get(); 
}

// Retorna um ponteiro editável para as amostras de áudio.
// Permite consultar e modificar os valores armazenados no vetor
int16_t* DadosAudio::get_amostras() {      
    return audio.get();
}

// Versão constante do getter anterior.
// Retorna um ponteiro para as amostras que permite apenas a leitura,
// impedindo que os valores sejam modificados através desse ponteiro.
// O const depois dos parênteses indica que o método não modifica
// os atributos do próprio objeto
const int16_t* DadosAudio::get_amostras() const {   
    return audio.get();
}

// Retorna a quantidade total de amostras armazenadas no vetor.
// O const indica que esse método não modifica o objeto
uint32_t DadosAudio::get_num_amostras() const { 
    return num_amostras; 
}

// Método responsável por substituir o vetor atual de amostras
// por um novo vetor.
// Recebe:
// - novas: ponteiro inteligente que possui o novo vetor.
// - quantidade: quantidade de amostras do novo vetor
void DadosAudio::substituir_amostras(std::unique_ptr<int16_t[]> novas, uint32_t quantidade){
    // Verifica se o novo ponteiro é nulo, mas foi informada
    // uma quantidade de amostras maior que zero.
    // Essa situação representa uma inconsistência nos dados recebidos
    if(novas == nullptr && quantidade > 0){
        // Lança uma exceção caso o novo vetor seja inválido
        throw std::invalid_argument("DadosAudio: vetor de amostras nulo, mas quantidade > 0");
    }

    // Calcula o tamanho do novo vetor em bytes.
    // Multiplica a quantidade de amostras pelo tamanho de cada elemento.
    // O cast para uint64_t evita overflow durante o cálculo
    uint64_t bytes = static_cast<uint64_t>(quantidade) * sizeof(int16_t);

    // Verifica se o tamanho do novo áudio ultrapassa o limite
    // permitido pelo formato WAV
    if(bytes > std::numeric_limits<uint32_t>::max() - 36){
        // Lança uma exceção caso o tamanho seja maior que o permitido
        throw std::length_error("DadosAudio: audio é grande demais para o formato WAV (limite de 4 GB)");
    }


    // Substitui o vetor antigo pelo novo vetor.
    // std::move transfere a propriedade do ponteiro inteligente novas
    // para audio.
    // Quando audio recebe o novo vetor, o vetor antigo é liberado
    // automaticamente pelo unique_ptr
    audio = std::move(novas);
    // Atualiza a quantidade de amostras armazenadas
    num_amostras = quantidade;
    // Atualiza o campo subchunk2_size do cabeçalho WAV
    // com o novo tamanho dos dados em bytes
    cabecalho.set_subchunk2_size(static_cast<uint32_t>(bytes));
}

// Retorna uma referência editável ao objeto cabecalho.
// Permite acessar e modificar diretamente os metadados do arquivo WAV 
CabecalhoWav& DadosAudio::get_cabecalho() { 
    return cabecalho; 
}

// Retorna uma referência constante ao cabeçalho.
// Permite consultar os metadados, mas não modificá-los através
// dessa referência
const CabecalhoWav& DadosAudio::get_cabecalho() const { 
    return cabecalho; 
}

// Retorna a quantidade de canais do áudio.
// O valor é obtido diretamente do cabeçalho WAV.
// Exemplo: 1 canal para mono e 2 canais para estéreo
uint16_t DadosAudio::get_num_canais() const {
    return cabecalho.get_num_de_canais();
}


// Retorna a taxa de amostragem do áudio, em Hz.
// Exemplo: 44100 significa 44100 amostras por segundo em cada canal
uint32_t DadosAudio::get_sample_rate() const {
    return cabecalho.get_sample_rate();
}

// Retorna a quantidade de bits utilizada para representar cada amostra.
// Exemplo: 16 bits por amostra
uint16_t DadosAudio::get_bits_per_sample() const {
    return cabecalho.get_bits_per_sample();
}

// Modifica a quantidade de canais do áudio.
// Recebe a nova quantidade e encaminha essa informação
// para o método correspondente do cabeçalho WAV
void DadosAudio::set_num_canais(uint16_t canais) {
    cabecalho.set_num_de_canais(canais);
}

// Modifica a taxa de amostragem do áudio.
// Recebe a nova frequência em Hz e atualiza o cabeçalho WAV
void DadosAudio::set_sample_rate(uint32_t sample_rate) {
    cabecalho.set_sample_rate(sample_rate);
}