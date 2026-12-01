#ifndef GERENCIADOR_BANCO_DADOS_HPP
#define GERENCIADOR_BANCO_DADOS_HPP

#include <cstdint>
#include <string>

//declarações antecipadas: evita incluir o sqlite3.h em quem usa esta classe
struct sqlite3;
struct sqlite3_stmt;

//Gerencia o banco de dados SQLite (um único arquivo): por enquanto, só o cadastro e o login de usuários
//O banco guarda o nome e a senha de cada usuário (versão simples, de estudo: a senha fica em texto comum)
//Todos os erros viram exceções da hierarquia ErroBancoDados (ver excecoes_banco.hpp)


#endif