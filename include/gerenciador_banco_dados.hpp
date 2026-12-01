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

class GerenciadorBancoDados {
    private:
        sqlite3 *db; //conexão com o arquivo do banco


        //Representa um comando SQL preparado. Libera os recursos sozinho no destrutor (RAII)
        //Os valores são enviados por "bind" (parâmetros ?1, ?2...), e não colados no texto do SQL.
        //Assim, um nome como  x'; DROP TABLE usuario; --  é tratado como texto comum (evita SQL injection)

        class Comando {
            private:
                sqlite3 *db;
                sqlite3_stmt *stmt;

            public:
                Comando(sqlite3 *db, const char *sql);
                ~Comando();
                Comando(const Comando &) = delete;
                Comando &operator=(const Comando &) = delete;

                void texto(int posicao, const std::string &valor);    //preenche o parâmetro número "posicao" (começa em 1)
                bool proxima_linha();                                  //true = há uma linha de resultado; false = acabou
                int64_t coluna_inteiro(int posicao);                   //lê a coluna da linha atual (começa em 0)
        };



};

#endif