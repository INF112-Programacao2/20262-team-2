#include "excecoes_banco.hpp"

ErroBancoDados::ErroBancoDados(const std::string& mensagem)
    : std::runtime_error("Erro de banco de dados: " + mensagem) {}

ErroBancoDados::~ErroBancoDados() noexcept {}

UsuarioJaExiste::UsuarioJaExiste(const std::string& nome)
    : ErroBancoDados("ja existe um usuario com o nome: " + nome) {}

UsuarioJaExiste::~UsuarioJaExiste() noexcept {}

PresetNaoEncontrado::PresetNaoEncontrado(const std::string& nome)
    : ErroBancoDados("preset nao encontrado: " + nome) {}

PresetNaoEncontrado::~PresetNaoEncontrado() noexcept {}

LoginInvalido::LoginInvalido()
    : ErroBancoDados("usuario ou senha incorretos.") {}

LoginInvalido::~LoginInvalido() noexcept {}