#include "gerenciador_banco_dados.hpp"
#include "excecoes_banco.hpp"
#include <sqlite3.h>
#include <stdexcept>

//comando

//construtor
GerenciadorBancoDados::Comando::Comando(sqlite3 *db, const char *sql)
    : db(db), stmt(nullptr) {
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw ErroBancoDados(std::string("comando SQL invalido: ") + sqlite3_errmsg(db));
}

//destrutor
GerenciadorBancoDados::Comando::~Comando() {
    sqlite3_finalize(stmt); //libera o comando (aceita nullptr)
}


//apenas envia os dados pra consulta SQL
void GerenciadorBancoDados::Comando::texto(int posicao, const std::string &valor) { //recebe a posicao do parametro e o texto que vai entrar no lugar
    //SQLITE_TRANSIENT: o SQLite faz uma cópia do texto, então "valor" pode ser destruído depois
    //valor.c_str() e valor.size() passam o tamanho correto da string de texto pro sql
    if (sqlite3_bind_text(stmt, posicao, valor.c_str(), static_cast<int>(valor.size()), SQLITE_TRANSIENT) != SQLITE_OK)
        throw ErroBancoDados(std::string("falha ao enviar um valor ao banco: ") + sqlite3_errmsg(db));
}

//executa o comando e passa pro proximo
bool GerenciadorBancoDados::Comando::proxima_linha() {
    int resultado = sqlite3_step(stmt); 
    if (resultado == SQLITE_ROW) //a consulta encontrou uma linha de resultado -> retorna true
        return true;
    if (resultado == SQLITE_DONE)//comando acabou, nao tem mais linhas pra retornar e buscar o resultado -> retorna false
        return false;
    throw ErroBancoDados(std::string("falha ao executar o comando: ") + sqlite3_errmsg(db));
}

//quando a funcao proxima_linha retorna true extrai o valor da coluna indicada 
int64_t GerenciadorBancoDados::Comando::coluna_inteiro(int posicao) {
    return static_cast<int64_t>(sqlite3_column_int64(stmt, posicao));
}



//Gerenciador


//construtor - abre ou cria o arquivo do banco, e inicializa as tabelas
GerenciadorBancoDados::GerenciadorBancoDados(const std::string &caminho_banco)
    : db(nullptr) { //inicializa com nullptr
    if (caminho_banco.empty())
        throw std::invalid_argument("O caminho do banco de dados nao pode ser vazio");

    int resultado = sqlite3_open_v2(caminho_banco.c_str(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (resultado != SQLITE_OK) {
        std::string motivo = (db != nullptr) ? sqlite3_errmsg(db) : "memoria insuficiente";
        sqlite3_close(db); //aceita nullptr
        db = nullptr;
        throw ErroBancoDados("nao foi possivel abrir o banco (" + caminho_banco + "): " + motivo);
    }

    //se criar as tabelas falhar, o destrutor nao é chamado (o objeto não chegou a ser criado) ai ja fecha aqui
    try {
        criar_tabelas();
    } catch (...) {
        sqlite3_close(db);
        db = nullptr;
        throw;
    }
}

//destrutor
GerenciadorBancoDados::~GerenciadorBancoDados() {
    sqlite3_close(db);
}

//so recebe dados que nao foram digitados/informados pelo usuario, nao tem a protecao de bind que comando tem, ou seja, poderia colocar um comando da sql como entrada e hackear o sistema
void GerenciadorBancoDados::executar(const char *sql) {
    char *mensagem = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &mensagem) != SQLITE_OK) { //exec -> faz tudo de uma vez, a diferença pro comando é que nao recebe parametros do usuario
        std::string motivo = (mensagem != nullptr) ? mensagem : "erro desconhecido";
        sqlite3_free(mensagem); //quando o exec falha o proprio sql ja cria uma mensagem de erro
        throw ErroBancoDados(motivo);
    }
}


//gera a tabela dos usuarios com id - usuario - senha - seguindo pequenas travas de seguranca
void GerenciadorBancoDados::criar_tabelas() {
    //COLLATE NOCASE: "Ana" e "ana" são o mesmo nome, mas letras com acento sao consideradas diferentes
    //UNIQUE: o próprio banco impede dois usuários com o mesmo nome 
    executar("CREATE TABLE IF NOT EXISTS usuario ("  //se a tabela ainda não existe cria ela 
             "  id INTEGER PRIMARY KEY AUTOINCREMENT," //cria o id alocados nas colunas e usados pra ler elas, AUTOINCREMENT aumenta o valor automatico e faz nunca repetir
             "  nome TEXT NOT NULL UNIQUE COLLATE NOCASE," //coloca o nome, nao pode ser vazio, nao pode ter dois iguais
             "  senha TEXT NOT NULL" //senha nao pode ser vazia 
             ");");
}


int64_t GerenciadorBancoDados::cadastrar_usuario(const std::string &nome, const std::string &senha) {
    if (nome.empty() || nome.size() > nome_max)
        throw std::invalid_argument("O nome de usuario deve ter de 1 a 50 caracteres");
    if (senha.empty() || senha.size() > senha_max)
        throw std::invalid_argument("A senha deve ter de 1 a 50 caracteres");

    if (existe_usuario(nome))
        throw UsuarioJaExiste(nome);

    Comando inserir(db, "INSERT INTO usuario (nome, senha) VALUES (?1, ?2);"); //usa comando inserir colocando os valores de nome e senha como binds que são valores na lista do banco
    inserir.texto(1, nome);
    inserir.texto(2, senha);
    inserir.proxima_linha();

    return static_cast<int64_t>(sqlite3_last_insert_rowid(db)); //retorna o id do usuario cadastrado
}


bool GerenciadorBancoDados::existe_usuario(const std::string &nome) {
    Comando buscar(db, "SELECT 1 FROM usuario WHERE nome = ?1;"); //busca a linha correspondente ao nome do usuario
    buscar.texto(1, nome); //coloca o nome de usuario digitado na bind ?1
    return buscar.proxima_linha();  //executa a busca na lista, se existir uma linha com o nome de usuario digitado retorna true 
}


int64_t GerenciadorBancoDados::autenticar(const std::string &nome, const std::string &senha) {
    //procura um usuário com esse nome e essa senha; se não achar, o login é recusado
    //(a mensagem é a mesma para "senha errada" e "usuário inexistente")
    Comando buscar(db, "SELECT id FROM usuario WHERE nome = ?1 AND senha = ?2;"); //denovo usando as binds inves dos valores em si por seguranca contra sql injection
    buscar.texto(1, nome); //procura so a linha que tem o nome e a senha
    buscar.texto(2, senha);

    if (!buscar.proxima_linha()) //se não encontrar a linha, ou seja, false, o login não existe com aqueles dados
        throw LoginInvalido();

    return buscar.coluna_inteiro(0); //se encontrar retorna o id do usuario
}