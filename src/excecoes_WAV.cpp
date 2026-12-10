
#include "excecoes_WAV.hpp" // Inclui o cabeçalho onde as classes de exceção foram declaradas.

// Implementa o construtor da classe ExcecaoWav.
// Recebe uma mensagem de erro como parâmetro.
ExcecaoWav::ExcecaoWav(const std::string& mensagem)
    // Encaminha a mensagem para o construtor da classe pai (std::runtime_error).
    : std::runtime_error(mensagem) {}

// Destrutor da classe ExcecaoWav.
// noexcept indica que ele não deve lançar exceções.
ExcecaoWav::~ExcecaoWav() noexcept {}

// Implementa o construtor da classe ArquivoNaoEncontrado.
// Recebe o caminho do arquivo que não foi encontrado.
ArquivoNaoEncontrado::ArquivoNaoEncontrado(const std::string& caminho)
    // Chama o construtor da classe base ExcecaoWav,
    // acrescentando uma mensagem específica sobre o arquivo não encontrado.
    : ExcecaoWav("Erro: arquivo nao encontrado: " + caminho) {}

// Destrutor da classe ArquivoNaoEncontrado.
ArquivoNaoEncontrado::~ArquivoNaoEncontrado() noexcept {}

// Implementa o construtor da classe FormatoWavInvalido.
// Recebe o motivo pelo qual o formato WAV é considerado inválido.
FormatoWavInvalido::FormatoWavInvalido(const std::string& motivo)
    // Encaminha uma mensagem específica para a classe base.
    : ExcecaoWav("Erro: formato de arquivo invalido: " + motivo) {}

// Destrutor da classe FormatoWavInvalido.
FormatoWavInvalido::~FormatoWavInvalido() noexcept {}

// Implementa o construtor da classe CaminhoInvalido.
// Recebe o motivo pelo qual o caminho é considerado inválido.
CaminhoInvalido::CaminhoInvalido(const std::string& motivo)
    // Encaminha uma mensagem específica para a classe base.
    : ExcecaoWav("Erro: caminho invalido: " + motivo) {}

// Destrutor da classe CaminhoInvalido.
CaminhoInvalido::~CaminhoInvalido() noexcept {}

// Implementa o construtor da classe ArquivoJaExiste.
// Recebe o caminho do arquivo que já existe.
ArquivoJaExiste::ArquivoJaExiste(const std::string& caminho)
    // Informa que o arquivo já existe e que é necessário usar a opção de sobrescrever.
    : ExcecaoWav("Erro: o arquivo ja existe (use a opcao de sobrescrever): " + caminho) {}

// Destrutor da classe ArquivoJaExiste.
ArquivoJaExiste::~ArquivoJaExiste() noexcept {}

// Implementa o construtor da classe ErroAcessoArquivo.
// Recebe uma mensagem explicando o problema de acesso ao arquivo.
ErroAcessoArquivo::ErroAcessoArquivo(const std::string& mensagem)
    // Encaminha a mensagem com uma identificação de erro de acesso ao arquivo.
    : ExcecaoWav("Erro de acesso ao arquivo: " + mensagem) {}

// Destrutor da classe ErroAcessoArquivo.
ErroAcessoArquivo::~ErroAcessoArquivo() noexcept {}
