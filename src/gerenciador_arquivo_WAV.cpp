
#include "gerenciador_arquivo_WAV.hpp" // Inclui a declaração da classe GerenciadorArquivoWav.
#include "excecoes_WAV.hpp"            // Inclui as exceções personalizadas utilizadas pelo programa.
#include <cctype>       // Permite utilizar funções de manipulação de caracteres, como tolower.
#include <cstring>      // Permite utilizar memcpy e memcmp para manipular e comparar bytes.
#include <cstdint>      // Disponibiliza tipos inteiros de tamanho fixo, como uint16_t e uint32_t.
#include <filesystem>   // C++17: permite verificar arquivos, pastas, caminhos e manipular arquivos.
#include <fstream>      // Biblioteca responsável pela leitura e escrita de arquivos no disco.
#include <limits>       // Permite consultar os limites máximos dos tipos numéricos.
#include <new>          // Disponibiliza std::bad_alloc, usada em erros de alocação de memória.
#include <iostream>     // Biblioteca de entrada e saída padrão.
#include <string>       // Permite trabalhar com textos.
#include <utility>      // Necessária para utilizar std::move.

// Cria um apelido (alias) para std::filesystem.
// Assim, podemos utilizar fs em vez de escrever std::filesystem toda vez.
namespace fs = std::filesystem;

// Destrutor da classe GerenciadorArquivoWav.
// Está vazio porque a classe não precisa liberar manualmente nenhum recurso aqui.
GerenciadorArquivoWav::~GerenciadorArquivoWav(){
}

// Verifica se o caminho do arquivo termina com a extensão .wav.
// Aceita tanto letras maiúsculas quanto minúsculas.
static bool tem_extensao_wav(const fs::path &caminho){
    // Obtém a extensão do caminho como uma string.
    std::string extensao = caminho.extension().string();

    // Percorre cada caractere da extensão.
    for(char &c : extensao){
        // Converte cada caractere para minúsculo.
        // O cast para unsigned char evita problemas com valores negativos.
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    // Retorna true se a extensão for .wav e false caso contrário.
    return extensao == ".wav";
}

// Lê um inteiro de 32 bits no formato little-endian a partir de 4 bytes.
// Little-endian significa que o byte menos significativo vem primeiro.
static uint32_t ler_u32(const unsigned char *b){
    // Combina os quatro bytes em um único número de 32 bits.
    // Os deslocamentos << colocam cada byte na posição correta.
    // O operador | combina os valores binários.
    return static_cast<uint32_t>(b[0]) | (static_cast<uint32_t>(b[1]) << 8) |
           (static_cast<uint32_t>(b[2]) << 16) | (static_cast<uint32_t>(b[3]) << 24);
}

// Lê um inteiro de 16 bits little-endian a partir de 2 bytes.
static uint16_t ler_u16(const unsigned char *b){
    // Combina os dois bytes para formar um número de 16 bits.
    return static_cast<uint16_t>(b[0] | (b[1] << 8));
}

// Implementa a função responsável por carregar um arquivo WAV.
// Recebe o caminho do arquivo e retorna um ponteiro para um objeto DadosAudio.
std::unique_ptr<DadosAudio> GerenciadorArquivoWav::carregar(const std::string &caminho){

    // Verifica se o caminho informado está vazio.
    if(caminho.empty()){
        // Lança uma exceção personalizada caso não exista um caminho informado.
        throw CaminhoInvalido("o caminho do arquivo de entrada esta vazio.");
    }

    // Arquivo inexistente (ou que é uma pasta): mensagem de erro (história 1).
    // error_code permite receber erros das operações do filesystem sem lançar
    // automaticamente uma exceção do tipo filesystem_error.
    std::error_code erro;

    // Converte a string recebida em um objeto path.
    fs::path origem(caminho);

    // Verifica se o caminho representa um arquivo comum existente.
    if(!fs::is_regular_file(origem, erro)){
        throw ArquivoNaoEncontrado(caminho);
    }

    // Tenta abrir o arquivo em modo binário.
    // std::ifstream é utilizado para leitura de arquivos.
    // std::ios::binary faz com que os bytes sejam lidos sem conversões de texto.
    std::ifstream arquivo(origem, std::ios::binary);

    // Verifica se o arquivo foi aberto corretamente.
    if(!arquivo.is_open()){
        // Lança uma exceção caso não seja possível abrir o arquivo.
        throw ErroAcessoArquivo("nao foi possivel abrir o arquivo (verifique as permissoes): " + caminho);
    }

    // Obtém o tamanho do arquivo em bytes.
    // uint64_t permite representar arquivos grandes.
    uint64_t tamanho_no_disco = fs::file_size(origem, erro);

    // Verifica se ocorreu algum erro ao consultar o tamanho.
    if(erro){
        throw ErroAcessoArquivo("nao foi possivel obter o tamanho do arquivo: " + caminho);
    }

    // Leitura do cabeçalho RIFF (12 bytes): "RIFF" + tamanho + "WAVE" (história 1).
    // unsigned char representa um byte.
    unsigned char riff[12];

    // read() lê uma quantidade de bytes do arquivo e armazena no vetor riff.
    // reinterpret_cast converte o ponteiro para o tipo exigido por read(), char*.
    // sizeof(riff) informa quantos bytes devem ser lidos.
    arquivo.read(reinterpret_cast<char*>(riff), sizeof(riff));

    // gcount() informa quantos bytes foram realmente lidos na última operação.
    // Se não foram lidos os 12 bytes esperados, o cabeçalho está incompleto.
    if(arquivo.gcount() != static_cast<std::streamsize>(sizeof(riff))){
        throw FormatoWavInvalido("o arquivo tem menos de 12 bytes, nao ha cabecalho WAV completo.");
    }

    // memcmp compara duas regiões de memória.
    // Retorna 0 quando os conteúdos são iguais.
    // Aqui verifica se o arquivo começa com RIFF e contém WAVE na posição esperada.
    if(std::memcmp(riff, "RIFF", 4) != 0 || std::memcmp(riff + 8, "WAVE", 4) != 0){
        throw FormatoWavInvalido("marcadores RIFF/WAVE nao encontrados.");
    }

    // Um .wav é uma sequência de chunks:
    // [identificador (4 bytes)] [tamanho (4 bytes)] [conteúdo].
    // O chunk data não precisa começar em uma posição fixa,
    // pois podem existir chunks extras antes dele.

    // Percorremos os chunks, guardando as informações do fmt
    // e procurando o chunk data.
    bool achou_fmt = false;

    // Variáveis que armazenam as informações do formato do áudio.
    uint16_t formato = 0, canais = 0, block_align = 0, bits = 0;
    uint32_t taxa = 0;
    uint32_t bytes_audio = 0;

    // Guarda a posição inicial dos dados de áudio dentro do arquivo.
    uint64_t inicio_dados = 0;

    // Indica se o chunk data já foi encontrado.
    bool achou_data = false;

    // A posição inicial do próximo chunk é 12,
    // pois os primeiros 12 bytes já foram utilizados pelo cabeçalho RIFF.
    uint64_t posicao = 12;

    // Percorre os chunks do arquivo WAV até encontrar o chunk data
    // ou chegar ao final do arquivo.
    while(posicao + 8 <= tamanho_no_disco){

        // Vetor que armazenará o identificador e o tamanho do chunk.
        unsigned char cab[8];

        // seekg() altera a posição de leitura do arquivo.
        // Neste caso, posiciona a leitura no início do próximo chunk.
        arquivo.seekg(static_cast<std::streamoff>(posicao));

        // read() lê os 8 bytes do cabeçalho do chunk.
        arquivo.read(reinterpret_cast<char*>(cab), sizeof(cab));

        // Verifica se os 8 bytes foram realmente lidos.
        if(arquivo.gcount() != static_cast<std::streamsize>(sizeof(cab))){
            break;
        }

        // Lê o tamanho do conteúdo do chunk, que está nos 4 bytes seguintes ao identificador.
        uint32_t tam_chunk = ler_u32(cab + 4);

        // Calcula onde começa o conteúdo do chunk.
        // Os primeiros 8 bytes são reservados para identificação e tamanho.
        uint64_t inicio_conteudo = posicao + 8;

        // Verifica se o identificador do chunk é "fmt ".
        if(std::memcmp(cab, "fmt ", 4) == 0){

            // O chunk fmt precisa ter pelo menos 16 bytes.
            if(tam_chunk < 16){
                throw FormatoWavInvalido("o chunk fmt e menor que 16 bytes.");
            }

            // Verifica se o conteúdo completo do chunk está dentro do arquivo.
            if(inicio_conteudo + tam_chunk > tamanho_no_disco){
                throw FormatoWavInvalido("o chunk fmt esta truncado (arquivo incompleto ou corrompido).");
            }

            // Só os primeiros 40 bytes são armazenados:
            // 16 bytes do formato PCM e até 24 bytes adicionais do formato extensível.
            unsigned char fmt[40] = {0};

            // Calcula quantos bytes serão lidos.
            // Se o chunk tiver menos de 40 bytes, lê o tamanho dele.
            // Caso contrário, lê apenas 40 bytes.
            std::streamsize a_ler = static_cast<std::streamsize>(tam_chunk < sizeof(fmt) ? tam_chunk : sizeof(fmt));

            // Lê o conteúdo do chunk fmt para o vetor fmt.
            arquivo.read(reinterpret_cast<char*>(fmt), a_ler);

            // Verifica se a leitura foi concluída corretamente.
            if(arquivo.gcount() != a_ler){
                throw ErroAcessoArquivo("falha ao ler o chunk fmt de: " + caminho);
            }

            // Extrai as informações do formato de áudio.
            // Cada informação é lida na posição correspondente do chunk.
            formato     = ler_u16(fmt);
            canais      = ler_u16(fmt + 2);
            taxa        = ler_u32(fmt + 4);
            block_align = ler_u16(fmt + 12);
            bits        = ler_u16(fmt + 14);

            // WAVE_FORMAT_EXTENSIBLE (0xFFFE):
            // o código real do formato fica nos 2 primeiros bytes do SubFormat,
            // na posição 24 do chunk.
            if(formato == 0xFFFE && tam_chunk >= 40){
                formato = ler_u16(fmt + 24);
            }

            // Indica que o chunk fmt foi encontrado e lido.
            achou_fmt = true;
        }

        // Caso o identificador do chunk seja "data".
        else if(std::memcmp(cab, "data", 4) == 0){

            // O chunk fmt precisa aparecer antes do chunk data neste programa.
            if(!achou_fmt){
                throw FormatoWavInvalido("o chunk data aparece antes do chunk fmt.");
            }

            // Guarda o tamanho dos dados de áudio em bytes.
            bytes_audio = tam_chunk;

            // Guarda a posição inicial dos dados de áudio no arquivo.
            inicio_dados = inicio_conteudo;

            // Indica que o chunk data foi encontrado.
            achou_data = true;

            // Interrompe a procura, pois o chunk desejado foi encontrado.
            break;
        }

        // Qualquer outro chunk (LIST, id3, fact, bext, C2PA etc.) será ignorado.

        // Chunks possuem tamanho par.
        // Se o tamanho do conteúdo for ímpar, existe um byte de preenchimento depois dele.
        // O operador & 1u verifica se o tamanho é ímpar.
        // A posição é atualizada para o início do próximo chunk.
        posicao = inicio_conteudo + tam_chunk + (tam_chunk & 1u);
    }

    // Verifica se o chunk fmt foi encontrado durante a leitura.
    if(!achou_fmt){
        throw FormatoWavInvalido("chunk fmt nao encontrado.");
    }

    // Verifica se o chunk data foi encontrado.
    if(!achou_data){
        throw FormatoWavInvalido("chunk data nao encontrado.");
    }

    // DadosAudio armazena amostras do tipo int16_t.
    // Por isso, o programa aceita somente áudio PCM de 16 bits.
    if(formato != 1 || bits != 16 || canais < 1 || block_align != canais * (bits / 8)){
        throw FormatoWavInvalido("somente WAV PCM de 16 bits e suportado.");
    }

    // Verifica se a taxa de amostragem é diferente de zero.
    if(taxa == 0){
        throw FormatoWavInvalido("a taxa de amostragem do arquivo e 0 Hz.");
    }

    // Monta um cabeçalho WAV padrão de 44 bytes,
    // utilizando as informações que foram extraídas do arquivo.
    CabecalhoWav cabecalho;

    // Configura o formato do cabeçalho com os dados lidos.
    cabecalho.configurar_formato(formato, canais, taxa, bits);

    // Verifica se o cabeçalho criado é válido e se o formato é suportado.
    if(!cabecalho.e_valido() || !cabecalho.e_suportado()){
        throw FormatoWavInvalido("somente WAV PCM de 16 bits e suportado.");
    }

    // O tamanho dos dados informado no chunk data não pode ultrapassar
    // a quantidade de bytes que realmente existe no arquivo.
    // Também evita alocar uma quantidade absurda de memória por causa de um cabeçalho corrompido.
    if(bytes_audio > tamanho_no_disco - inicio_dados){
        throw FormatoWavInvalido("o cabecalho informa mais dados do que o arquivo possui (arquivo truncado ou corrompido).");
    }

    // Atualiza o tamanho dos dados de áudio no cabeçalho.
    cabecalho.set_subchunk2_size(bytes_audio);

    // Só aceita uma quantidade de bytes que represente frames completos.
    // Um frame contém uma amostra de cada canal.
    uint32_t bytes_por_frame = cabecalho.get_num_de_canais() * sizeof(int16_t);

    // Verifica se o tamanho dos dados é divisível pelo tamanho de um frame.
    if(bytes_audio % bytes_por_frame != 0){
        throw FormatoWavInvalido("o tamanho dos dados nao e multiplo do tamanho de um frame de audio.");
    }

    // Calcula o número total de amostras.
    // bytes_audio representa o total de bytes dos dados de áudio.
    // Cada amostra int16_t ocupa 2 bytes.
    uint32_t num_amostras = bytes_audio / sizeof(int16_t);

    // Alocação dinâmica de memória apenas para a quantidade necessária de amostras.
    // unique_ptr garante a liberação automática da memória,
    // inclusive se a leitura abaixo lançar uma exceção.
    std::unique_ptr<int16_t[]> amostras;

    try{
        // make_unique aloca um vetor dinâmico de int16_t.
        amostras = std::make_unique<int16_t[]>(num_amostras);
    }
    // Captura um possível erro de falta de memória.
    catch(const std::bad_alloc&){
        throw ExcecaoWav("memoria insuficiente para carregar o audio.");
    }

    // Leitura dos dados brutos de áudio para a memória RAM,
    // começando na posição inicial do chunk data.
    // clear() limpa os indicadores de erro do fluxo antes de uma nova operação.
    arquivo.clear();

    // seekg() posiciona novamente a leitura no início dos dados de áudio.
    arquivo.seekg(static_cast<std::streamoff>(inicio_dados));

    // read() lê os bytes de áudio do arquivo e os armazena no vetor amostras.
    // get() fornece o ponteiro gerenciado pelo unique_ptr.
    arquivo.read(reinterpret_cast<char*>(amostras.get()), bytes_audio);

    // Verifica se todos os bytes de áudio foram lidos.
    if(arquivo.gcount() != static_cast<std::streamsize>(bytes_audio)){
        throw ErroAcessoArquivo("falha ao ler os dados de audio de: " + caminho);
    }

    // Retorna um novo objeto DadosAudio encapsulado em unique_ptr.
    // std::move transfere a propriedade do vetor de amostras para o objeto DadosAudio.
    return std::make_unique<DadosAudio>(cabecalho, std::move(amostras), num_amostras);
}

// Implementa a função responsável por exportar os dados de áudio para um arquivo WAV.
// Recebe o caminho de destino, os dados de áudio e uma opção que indica se pode sobrescrever.
void GerenciadorArquivoWav::exportar(const std::string &caminho, const DadosAudio &dados, bool sobrescrever){

    // Validação do nome e do caminho (história 2).
    // Verifica se o caminho informado está vazio.
    if(caminho.empty()){
        throw CaminhoInvalido("o caminho esta vazio.");
    }

    // Converte o caminho recebido em um objeto filesystem::path.
    fs::path destino(caminho);

    // Verifica se o caminho possui um nome de arquivo.
    if(!destino.has_filename()){
        throw CaminhoInvalido("falta o nome do arquivo em: " + caminho);
    }

    // Verifica se o arquivo possui a extensão .wav.
    if(!tem_extensao_wav(destino)){
        throw CaminhoInvalido("o nome do arquivo deve terminar em .wav: " + caminho);
    }

    // Cria um objeto para receber possíveis erros das operações do filesystem.
    std::error_code erro;

    // Obtém a pasta de destino.
    // Se o caminho não informar uma pasta, utiliza "." (diretório atual).
    fs::path pasta = destino.has_parent_path() ? destino.parent_path() : fs::path(".");

    // Verifica se a pasta de destino existe e é realmente um diretório.
    if(!fs::is_directory(pasta, erro)){
        throw CaminhoInvalido("a pasta de destino nao existe: " + pasta.string());
    }

    // Verifica se o destino informado é uma pasta, e não um arquivo.
    if(fs::is_directory(destino, erro)){
        throw CaminhoInvalido("o destino e uma pasta, nao um arquivo: " + caminho);
    }

    // Verifica se o arquivo já existe e se a opção de sobrescrever está desativada.
    if(fs::exists(destino, erro) && !sobrescrever){
        throw ArquivoJaExiste(caminho);
    }

    // Cabeçalho atualizado de acordo com o áudio final (história 2).

    // Calcula o tamanho dos dados de áudio em bytes.
    // O cast para uint64_t permite realizar a multiplicação em um tipo maior.
    uint64_t bytes_audio = static_cast<uint64_t>(dados.get_num_amostras()) * sizeof(int16_t);

    // Verifica se o áudio ultrapassa o limite de tamanho permitido pelo formato WAV.
    if(bytes_audio > std::numeric_limits<uint32_t>::max() - 36){
        throw ExcecaoWav("o audio e grande demais para o formato WAV (limite de 4 GB).");
    }

    // Obtém uma cópia do cabeçalho armazenado no objeto DadosAudio.
    CabecalhoWav cabecalho = dados.get_cabecalho();

    // Atualiza o tamanho dos dados de áudio no cabeçalho.
    // Esse método também recalcula o tamanho do arquivo.
    cabecalho.set_subchunk2_size(static_cast<uint32_t>(bytes_audio));

    // Integridade: não grava um arquivo que o próprio programa não conseguiria ler de volta.
    // Verifica se o cabeçalho é válido e se o formato é suportado.
    if(!cabecalho.e_valido() || !cabecalho.e_suportado()){
        throw ExcecaoWav("o cabecalho do audio e invalido (canais ou taxa de amostragem incorretos); nada foi gravado.");
    }

    // Verifica se o número de amostras é múltiplo do número de canais.
    // Isso garante que os dados terminem em um frame completo.
    if(dados.get_num_amostras() % cabecalho.get_num_de_canais() != 0){
        throw ExcecaoWav("o audio termina no meio de um frame (amostras nao sao multiplo do numero de canais); nada foi gravado.");
    }

    // Gravação segura: primeiro em um arquivo temporário.
    // Se algo falhar durante a gravação, o arquivo original continua intacto.
    fs::path temporario = destino;

    // Acrescenta .tmp ao nome do arquivo para criar o caminho temporário.
    temporario += ".tmp";

    // Indica se a gravação foi concluída corretamente.
    bool gravou = false;

    // Abre um escopo para que o arquivo temporário seja fechado ao final dele.
    {
        // ofstream é utilizado para escrever em arquivos.
        // binary indica modo binário e trunc limpa o conteúdo anterior do arquivo temporário.
        std::ofstream saida(temporario, std::ios::binary | std::ios::trunc);

        // Verifica se o arquivo temporário foi aberto corretamente.
        if(!saida.is_open()){
            throw ErroAcessoArquivo("nao foi possivel criar o arquivo de saida (verifique as permissoes): " + caminho);
        }

        // Escreve o cabeçalho WAV no arquivo de saída.
        // write() recebe o endereço dos dados e a quantidade de bytes que devem ser gravados.
        saida.write(reinterpret_cast<const char*>(&cabecalho), TAMANHO_CABECALHO_WAV);

        // Escreve os dados brutos de áudio logo depois do cabeçalho.
        // get_amostras() fornece o endereço do vetor de amostras.
        saida.write(reinterpret_cast<const char*>(dados.get_amostras()), static_cast<std::streamsize>(bytes_audio));

        // flush() força o envio dos dados armazenados temporariamente no fluxo para o arquivo.
        saida.flush();

        // tellp() informa a posição atual de escrita no arquivo.
        // Essa posição deve corresponder ao tamanho do cabeçalho mais os dados de áudio.
        std::streamoff escritos = saida.tellp();

        // good() verifica se o fluxo continua sem erros.
        // A gravação só é considerada bem-sucedida se não houver erros
        // e se a quantidade de bytes escritos for a esperada.
        gravou = saida.good() && escritos == static_cast<std::streamoff>(TAMANHO_CABECALHO_WAV + bytes_audio);

    } // O arquivo temporário é fechado automaticamente ao sair deste escopo.

    // Se a gravação falhou, remove o arquivo temporário e lança uma exceção.
    if(!gravou){
        fs::remove(temporario, erro);
        throw ErroAcessoArquivo("falha ao gravar o arquivo (disco cheio ou sem permissao?): " + caminho);
    }

    // Tenta renomear o arquivo temporário para o nome final.
    // Isso substitui o arquivo original quando o sistema de arquivos permite.
    fs::rename(temporario, destino, erro);

    // Verifica se ocorreu algum erro durante a renomeação.
    if(erro){
        // Cria outro error_code para receber possíveis erros durante a remoção.
        std::error_code ignorado;

        // Remove o arquivo temporário caso não tenha sido possível finalizar a gravação.
        fs::remove(temporario, ignorado);

        // Lança uma exceção informando o problema ocorrido.
        throw ErroAcessoArquivo("nao foi possivel finalizar a gravacao em " + caminho + ": " + erro.message());
    }
}
