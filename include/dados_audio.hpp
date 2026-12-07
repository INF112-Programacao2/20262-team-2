#ifndef DADOS_AUDIO_HPP
#define DADOS_AUDIO_HPP

// Biblioteca que fornece tipos inteiros com tamanho definido,
// como int16_t (inteiro de 16 bits) e uint32_t (inteiro de 32 bits)
#include <cstdint>

// Biblioteca que fornece ponteiros inteligentes, como unique_ptr,
// responsáveis por gerenciar automaticamente a memória dinâmica
#include <memory>

// Inclui o arquivo que contém a definição da estrutura CabecalhoWav
#include "cabecalho_WAV.hpp"

// Classe responsável por armazenar os dados de um arquivo de áudio WAV
// na memória RAM, incluindo seu cabeçalho e suas amostras de áudio
class DadosAudio {
private:

    // Armazena o cabeçalho do arquivo WAV
    // Contém os metadados do áudio, como número de canais,
    // taxa de amostragem e quantidade de bits por amostra
    // Como é um objeto de outra classe/estrutura, temos uma composição
    CabecalhoWav cabecalho;

    // int16_t é um tipo inteiro com sinal de 16 bits.
    // É utilizado para armazenar o valor numérico de cada amostra de áudio.

    // unique_ptr é um ponteiro inteligente que gerencia automaticamente
    // a memória alocada dinamicamente.
    // O [] indica que ele aponta para um vetor de elementos.
    // Assim, audio armazena o endereço do vetor de amostras do áudio.
    std::unique_ptr<int16_t[]> audio; 

    // Armazena a quantidade de amostras existentes no vetor de áudio.
    // uint32_t é um inteiro sem sinal de 32 bits.
    uint32_t num_amostras;

public:
    
    // Construtor da classe
    // É chamado quando um objeto DadosAudio é criado
    // Recebe:
    // - cabecalho: referência constante ao cabeçalho WAV
    // - audio: ponteiro inteligente que recebe a propriedade do vetor
    // - num_amostras: quantidade de amostras do áudio
    DadosAudio(const CabecalhoWav &cabecalho, std::unique_ptr<int16_t[]> audio, uint32_t num_amostras);

    // Destrutor da classe
    // É executado quando o objeto é destruído
    // A memória do vetor de áudio é liberada automaticamente
    // pelo unique_ptr, portanto não precisamos utilizar delete[]
    ~DadosAudio();

    // Impede que objetos DadosAudio sejam copiados
    // O = delete informa ao compilador que essa operação não pode ser utilizada
    // Isso evita problemas porque unique_ptr não permite que dois objetos
    // sejam proprietários do mesmo vetor de memória
    DadosAudio(const DadosAudio&) = delete;
    // Também impede a atribuição de um objeto DadosAudio a outro
    DadosAudio& operator=(const DadosAudio&) = delete;


    // Getters das amostras de áudio
    // Retorna um ponteiro para as amostras
    // Permite acessar e modificar os valores do vetor
    int16_t* get_amostras();

    // Retorna um ponteiro para as amostras sem permitir modificá-las
    // O const depois dos parênteses indica que o método não modifica
    // os atributos do próprio objeto
    const int16_t* get_amostras() const;

    // Retorna um ponteiro para o vetor de áudio
    // Permite acessar e modificar suas amostras
    int16_t* get_audio();

    // Retorna a quantidade de amostras armazenadas no vetor
    // O const indica que esse método não modifica o objeto
    uint32_t get_num_amostras() const;

    // Substitui o vetor atual de amostras por um novo vetor
    // Recebe:
    // - novas: ponteiro inteligente que possui o novo vetor
    // - quantidade: quantidade de amostras do novo vetor
    // Também atualiza o tamanho do bloco de dados no cabeçalho WAV,
    // para manter as informações do áudio consistentes
    void substituir_amostras(std::unique_ptr<int16_t[]> novas, uint32_t quantidade);


    // Getters do cabeçalho WAV
    // Retorna uma referência ao cabeçalho, permitindo consultar e modificar
    // seus campos
    CabecalhoWav& get_cabecalho();

    // Retorna uma referência constante ao cabeçalho
    // Permite consultar seus campos, mas não modificá-los
    const CabecalhoWav& get_cabecalho() const;


    // Getters e setters dos metadados utilizados pelos filtros DSP
    // Retorna a quantidade de canais de áudio
    // Exemplo: 1 para mono e 2 para estéreo
    uint16_t get_num_canais() const;

    // Retorna a taxa de amostragem do áudio
    // Representa quantas amostras são reproduzidas por segundo
    uint32_t get_sample_rate() const;

    // Retorna a quantidade de bits utilizada para representar cada amostra
    // Exemplo: 16 bits por amostra
    uint16_t get_bits_per_sample() const;

    // Modifica a quantidade de canais do áudio
    void set_num_canais(uint16_t canais);

    // Modifica a taxa de amostragem do áudio
    void set_sample_rate(uint32_t sample_rate);

};

#endif
