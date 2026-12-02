#ifndef GERENCIADOR_BANCO_DADOS_HPP
#define GERENCIADOR_BANCO_DADOS_HPP

#include <cstdint>
#include <string>
#include <memory>
#include "cadeia_filtros.hpp"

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
                std::string coluna_texto(int posicao);                 //lê a coluna da linha atual (começa em 0)
                void inteiro(int posicao, int64_t valor);
        };

        //variaveis constantes que limitam nome e senha
        static constexpr uint32_t nome_max = 50;
        static constexpr uint32_t senha_max = 50;

        void executar(const char *sql);  //executa um comando simples, sem parâmetros nem resultado
        void criar_tabelas(); //gera a tabela do banco

         
        bool existe_id_usuario(int64_t id_usuario);
        int64_t buscar_id_preset(int64_t id_usuario, const std::string &nome); //devolve 0 se o preset não existe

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
        

        //---------------- usuários ----------------
        //cadastra um usuário e devolve o id dele
        //nome e senha: de 1 a 50 caracteres (o nome não diferencia maiúsculas de minúsculas: "Ana" e "ana" são o mesmo)
        //lança std::invalid_argument se nome ou senha forem inválidos, e UsuarioJaExiste se o nome já está em uso
        int64_t cadastrar_usuario(const std::string &nome, const std::string &senha);

        //login: devolve o id do usuário se nome e senha estiverem corretos; lança LoginInvalido caso contrário
        int64_t autenticar(const std::string &nome, const std::string &senha);

        bool existe_usuario(const std::string &nome);

        //---------------- presets ----------------

        //salva a cadeia como um preset do usuário; se o usuário já tem um preset com esse nome, ele é substituido pelo novo
        //(use existe_preset antes se quiser pedir confirmação). A gravação se algo falhar, nada muda
        //nome do preset: de 1 a 50 caracteres (sem diferenciar maiúsculas de minúsculas)
        //lança std::invalid_argument se o nome for inválido ou se a cadeia tiver outra cadeia dentro,
        //e ErroBancoDados se o usuário não existir
        void salvar_preset(int64_t id_usuario, const std::string &nome, const CadeiaFiltros &cadeia);

        //recria a cadeia de filtros salva (os filtros voltam na mesma ordem e com os mesmos parâmetros)
        //lança PresetNaoEncontrado se o usuário não tem esse preset, e ErroBancoDados se o preset estiver corrompido
        std::unique_ptr<CadeiaFiltros> carregar_preset(int64_t id_usuario, const std::string &nome);

        bool existe_preset(int64_t id_usuario, const std::string &nome);

        //devolve os nomes dos presets do usuário em ordem alfabética; "quantidade" recebe quantos são
        std::unique_ptr<std::string[]> listar_presets(int64_t id_usuario, uint32_t &quantidade);

        //apaga o preset do usuário (e os filtros dele); devolve false se ele não existe
        bool excluir_preset(int64_t id_usuario, const std::string &nome);
};

#endif