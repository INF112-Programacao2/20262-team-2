#ifndef EXCECOES_BANCO_HPP
#define EXCECOES_BANCO_HPP

#include <stdexcept>
#include <string>

//Hierarquia de exceções do módulo de banco de dados (usuários e, depois, presets)

// Todas herdam de ErroBancoDados (que herda de std::runtime_error), então quem chama pode tratar
// qualquer erro do banco com um único catch (const ErroBancoDados&) ou distinguir cada caso

//Base de todas as exceções do banco de dados 
class ErroBancoDados : public std::runtime_error {
public:
    explicit ErroBancoDados(const std::string& mensagem);
    ~ErroBancoDados() noexcept override;
};

// Tentativa de cadastrar um nome de usuário que já existe
class UsuarioJaExiste : public ErroBancoDados {
public:
    explicit UsuarioJaExiste(const std::string& nome);
    ~UsuarioJaExiste() noexcept override;
};

// Preset (cadeia de filtros salva) não encontrado para o usuário
class PresetNaoEncontrado : public ErroBancoDados {
public:
    explicit PresetNaoEncontrado(const std::string& nome);
    ~PresetNaoEncontrado() noexcept override;
};

// Login recusado: usuário inexistente ou senha incorreta
// (a mensagem é a mesma nos dois casos, para não revelar quais nomes de usuário existem)
class LoginInvalido : public ErroBancoDados {
public:
    LoginInvalido();
    ~LoginInvalido() noexcept override;
};

#endif