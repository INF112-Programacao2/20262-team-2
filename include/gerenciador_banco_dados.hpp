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
                sqlite3_stmt *stmt; //stmt = statement = comando

            public:
                Comando(sqlite3 *db, const char *sql);
                ~Comando();
                Comando(const Comando &) = delete;
                Comando &operator=(const Comando &) = delete;

                void texto(int posicao, const std::string &valor);    //preenche o parâmetro número "posicao" (começa em 1)
                bool proxima_linha();                                  //true = há uma linha de resultado; false = acabou
                int64_t coluna_inteiro(int posicao);                   //lê a coluna da linha atual (começa em 0)
        };

        //variaveis constantes que limitam nome e senha
        static constexpr uint32_t nome_max = 50;
        static constexpr uint32_t senha_max = 50;

        void executar(const char *sql);  //executa um comando simples, sem parâmetros nem resultado
        void criar_tabelas(); //gera a tabela do banco

        public:

        //abre o banco no arquivo indicado (cria se não existir); ":memory:" cria um banco temporário só na memória (útil em testes)
        //lança ErroBancoDados se não conseguir abrir
        explicit GerenciadorBancoDados(const std::string &caminho_banco);
        ~GerenciadorBancoDados();

        //a classe é dona da conexão com o banco: não pode ser copiada nem movida
        GerenciadorBancoDados(const GerenciadorBancoDados &) = delete;
        GerenciadorBancoDados &operator=(const GerenciadorBancoDados &) = delete;
        GerenciadorBancoDados(GerenciadorBancoDados &&) = delete;
        GerenciadorBancoDados &operator=(GerenciadorBancoDados &&) = delete;
        
        //cadastra um usuário e devolve o id dele
        //nome e senha: de 1 a 50 caracteres (o nome não diferencia maiúsculas de minúsculas: "Ana" e "ana" são o mesmo)
        //lança std::invalid_argument se nome ou senha forem inválidos, e UsuarioJaExiste se o nome já está em uso
        int64_t cadastrar_usuario(const std::string &nome, const std::string &senha);

        //login: devolve o id do usuário se nome e senha estiverem corretos; lança LoginInvalido caso contrário
        int64_t autenticar(const std::string &nome, const std::string &senha);

        bool existe_usuario(const std::string &nome);
};

#endif