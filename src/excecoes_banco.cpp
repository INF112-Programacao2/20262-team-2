
#include "excecoes_banco.hpp" // Inclui o cabeçalho onde as classes de exceção foram declaradas.

// Implementa o construtor da classe ErroBancoDados.
// Recebe uma mensagem de erro como parâmetro.
ErroBancoDados::ErroBancoDados(const std::string& mensagem)
    // Chama o construtor da classe pai (std::runtime_error),
    // acrescentando um texto padrão antes da mensagem recebida.
    : std::runtime_error("Erro de banco de dados: " + mensagem) {}

// Destrutor da classe ErroBancoDados.
// noexcept indica que ele não deve lançar exceções.
ErroBancoDados::~ErroBancoDados() noexcept {}

// Implementa o construtor da classe UsuarioJaExiste.
// Recebe o nome do usuário que já está cadastrado.
UsuarioJaExiste::UsuarioJaExiste(const std::string& nome)
    // Chama o construtor da classe ErroBancoDados,
    // informando que já existe um usuário com aquele nome.
    : ErroBancoDados("ja existe um usuario com o nome: " + nome) {}

// Destrutor da classe UsuarioJaExiste.
UsuarioJaExiste::~UsuarioJaExiste() noexcept {}

// Implementa o construtor da classe PresetNaoEncontrado.
// Recebe o nome do preset que não foi localizado.
PresetNaoEncontrado::PresetNaoEncontrado(const std::string& nome)
    // Encaminha uma mensagem específica para a classe base ErroBancoDados.
    : ErroBancoDados("preset nao encontrado: " + nome) {}

// Destrutor da classe PresetNaoEncontrado.
PresetNaoEncontrado::~PresetNaoEncontrado() noexcept {}

// Implementa o construtor da classe LoginInvalido.
// Não precisa receber parâmetros, pois a mensagem é fixa.
LoginInvalido::LoginInvalido()
    // Encaminha a mensagem de erro para a classe base.
    : ErroBancoDados("usuario ou senha incorretos.") {}

// Destrutor da classe LoginInvalido.
LoginInvalido::~LoginInvalido() noexcept {}
