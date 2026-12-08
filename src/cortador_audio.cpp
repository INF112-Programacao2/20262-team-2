// Inclui o arquivo de cabeçalho que contém a declaração da classe CortadorAudio
#include "cortador_audio.hpp"

// Biblioteca que fornece algoritmos prontos, como std::copy,
// utilizado para copiar as amostras de áudio
#include <algorithm>

// Biblioteca matemática, utilizada para verificar se um número é finito
#include <cmath>

// Biblioteca que fornece tipos inteiros de tamanho definido,
// como int16_t e uint32_t
#include <cstdint>

// Biblioteca que fornece ponteiros inteligentes, como unique_ptr,
// responsáveis pelo gerenciamento automático da memória dinâmica
#include <memory>

// Biblioteca que fornece exceções, utilizadas para informar erros
// quando alguma operação não pode ser realizada
#include <stdexcept>

// Biblioteca que fornece std::move, utilizado para transferir
// a propriedade de um objeto para outro
#include <utility>


// Construtor da classe CortadorAudio
// Recebe o tempo inicial e o tempo final do corte, ambos em milissegundos
// O : inicio_ms(inicio_ms), fim_ms(fim_ms) é a lista de inicialização
// Ela atribui os valores recebidos aos atributos da classe
CortadorAudio::CortadorAudio(double inicio_ms, double fim_ms)
    : inicio_ms(inicio_ms), fim_ms(fim_ms) {

    // Verifica se o tempo inicial é um número válido e não negativo
    // std::isfinite verifica se o valor não é infinito nem NaN (valor inválido)
    // Se alguma condição for verdadeira, lança uma exceção    
    if (!std::isfinite(inicio_ms) || inicio_ms < 0.0) {
        // std::invalid_argument informa que um argumento recebido
        // pela função possui um valor inválido
        throw std::invalid_argument("CortadorAudio: o inicio do corte deve ser um numero finito >= 0");
    }
    // Verifica se o tempo final é válido.
    // ate_o_fim representa a opção de cortar até o final do áudio.
    //
    // Se fim_ms for diferente de ate_o_fim, verifica se:
    // - É um número finito.
    // - É maior que o tempo inicial
    if (fim_ms != ate_o_fim && (!std::isfinite(fim_ms) || fim_ms <= inicio_ms)) {
        throw std::invalid_argument("CortadorAudio: o fim do corte deve ser um numero finito maior que o inicio");
    }
}

// Getter que retorna o tempo inicial do corte em milissegundos.
// O const indica que esse método não modifica os atributos do objeto
double CortadorAudio::get_inicio_ms() const {
    return inicio_ms;
}

// Getter que retorna o tempo final do corte em milissegundos
double CortadorAudio::get_fim_ms() const {
    return fim_ms;
}

// Método responsável por realizar o corte do áudio.
// Recebe um objeto DadosAudio por referência, permitindo modificar
// diretamente o áudio original, sem precisar criar uma cópia.
// O const no final indica que o método não modifica os atributos
// do objeto CortadorAudio
void CortadorAudio::cortar(DadosAudio &audio) const {

    // Obtém um ponteiro constante para o vetor de amostras do áudio.
    // O const indica que não podemos modificar os valores das amostras
    // através desse ponteiro
    const int16_t *amostras = audio.get_amostras();

    // Obtém a quantidade total de amostras armazenadas no vetor.
    // Como os canais são intercalados (L R L R...), essa quantidade
    // inclui as amostras de todos os canais
    const uint32_t total_amostras = audio.get_num_amostras();

    // Obtém a quantidade de canais do áudio.
    // Exemplo: 1 para mono e 2 para estéreo
    const uint32_t canais = audio.get_num_canais();

    // Obtém a taxa de amostragem do áudio (frequência em Hz).
    // static_cast<double> converte o valor para double,
    // permitindo realizar os cálculos com números decimais
    const double fs = static_cast<double>(audio.get_sample_rate());


    // Verifica se existem dados válidos para realizar o corte.
    // - amostras == nullptr: o ponteiro não aponta para um vetor.
    // - total_amostras == 0: não existem amostras.
    // - canais == 0: quantidade de canais inválida.
    // - fs <= 0.0: taxa de amostragem inválida
    if (amostras == nullptr || total_amostras == 0 || canais == 0 || fs <= 0.0) {
        // Lança uma exceção caso não exista áudio válido para cortar
        throw std::out_of_range("CortadorAudio: nao ha audio para cortar");
    }

    // Converte a quantidade total de amostras em frames.
    // Um frame representa o conjunto de amostras de todos os canais
    // em um mesmo instante.
    // Exemplo: em um áudio estéreo, cada frame possui 2 amostras (L e R)
    const uint64_t total_frames = total_amostras / canais;

    // Converte o tempo inicial, que está em milissegundos,
    // para a posição correspondente em frames.
    // Multiplica o tempo pela taxa de amostragem e divide por 1000
    // para converter milissegundos em segundos
    const double pos_inicio = inicio_ms * fs / 1000.0;

    // Verifica se a posição inicial está além da quantidade total de frames.
    // Se estiver, significa que o usuário tentou iniciar o corte
    // depois do final do áudio
    if (pos_inicio >= static_cast<double>(total_frames)) {
        // Lança uma exceção informando que a posição inicial é inválida
        throw std::out_of_range("CortadorAudio: o inicio do corte esta alem da duracao do audio");
    }

    // Converte a posição inicial de double para uint64_t.
    // Essa conversão elimina a parte decimal, obtendo um índice inteiro
    // para identificar o frame onde o corte deve começar
    const uint64_t frame_inicio = static_cast<uint64_t>(pos_inicio);

    // Inicialmente, define o frame final como o último frame do áudio.
    // Isso também permite cortar até o final quando essa opção é utilizada
    uint64_t frame_fim = total_frames;

    // Verifica se o usuário definiu um tempo final específico.
    // Se fim_ms for igual a ate_o_fim, o corte continuará até o final
    if (fim_ms != ate_o_fim) {
        // Converte o tempo final de milissegundos para a posição em frames
        const double pos_fim = fim_ms * fs / 1000.0;
        // Verifica se a posição final está dentro da duração do áudio.
        // Caso esteja, converte essa posição para um índice inteiro
        if (pos_fim < static_cast<double>(total_frames)) {
            // Converte a posição final para um número inteiro de frames.
            // A parte decimal é descartada inicialmente
            frame_fim = static_cast<uint64_t>(pos_fim);
        
            // Se sobrou uma parte decimal, avança um frame.
            // Isso evita que o corte termine antes do tempo solicitado
            if (pos_fim > static_cast<double>(frame_fim)) {
                frame_fim++;
            }
            // Garante que o frame final não ultrapasse o limite do áudio
            if (frame_fim > total_frames) {
                frame_fim = total_frames;
           }
        }
    }

    // Verifica se o frame final é menor ou igual ao inicial.
    // Se isso acontecer, mas o frame inicial ainda estiver dentro do áudio,
    // garante pelo menos um frame no trecho selecionado
    if (frame_fim <= frame_inicio && frame_inicio < total_frames) {
        frame_fim = frame_inicio + 1;
    }
    
    // Verifica novamente se o trecho selecionado está vazio ou inválido.
    // Caso esteja, lança uma exceção para impedir a realização do corte
    if (frame_fim <= frame_inicio) {
        throw std::out_of_range("CortadorAudio: o trecho selecionado ficou vazio");
    }

    // Calcula a quantidade de amostras que o novo vetor terá.
    // Primeiro calcula quantos frames foram selecionados.
    // Depois multiplica pela quantidade de canais para obter
    // o total de amostras de todos os canais
    const uint64_t novas_amostras = (frame_fim - frame_inicio) * canais;

    // Cria um novo vetor dinâmico para armazenar somente as amostras
    // correspondentes ao trecho selecionado.
    // std::make_unique cria um unique_ptr automaticamente.
    // int16_t[] indica que será criado um vetor de inteiros de 16 bits.
    // static_cast<std::size_t> converte a quantidade para o tipo
    // utilizado para representar tamanhos de memória
    auto novo = std::make_unique<int16_t[]>(static_cast<std::size_t>(novas_amostras));

    // Copia as amostras do trecho selecionado para o novo vetor.
    // amostras + frame_inicio * canais:
    // indica a posição inicial de onde a cópia deve começar.
    // amostras + frame_fim * canais:
    // indica a posição final da cópia (não é incluída).
    // novo.get():
    // obtém o ponteiro comum para o vetor criado.
    // std::copy copia os elementos do intervalo indicado
    // para dentro do novo vetor
    std::copy(amostras + frame_inicio * canais, amostras + frame_fim * canais, novo.get());

    
    // Substitui o vetor antigo pelo novo vetor contendo apenas
    // o trecho selecionado.
    // std::move transfere a propriedade do novo vetor para o objeto DadosAudio.
    // O vetor antigo é liberado automaticamente pelo unique_ptr.
    // Também atualiza a quantidade de amostras e as informações
    // correspondentes no cabeçalho WAV
    audio.substituir_amostras(std::move(novo), static_cast<uint32_t>(novas_amostras));
}


    // Sobrecarga do método cortar.
    // Permite realizar um corte informando diretamente o áudio,
    // o tempo inicial e o tempo final, sem precisar criar previamente
    // um objeto CortadorAudio.
    // Cria um objeto temporário CortadorAudio com os tempos recebidos
    // e utiliza o método cortar para executar a operação
    void CortadorAudio::cortar(DadosAudio &audio, double inicio_ms, double fim_ms) {
        // Cria um objeto CortadorAudio com os parâmetros recebidos
        CortadorAudio cortador(inicio_ms, fim_ms);
        // Chama o método cortar do objeto criado,
        // realizando o corte diretamente no áudio recebido
        cortador.cortar(audio);
}
