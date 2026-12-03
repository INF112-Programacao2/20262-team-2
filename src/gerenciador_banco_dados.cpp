#include "gerenciador_banco_dados.hpp"
#include "excecoes_banco.hpp"
#include"fabrica_filtros.hpp"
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

//recebe os valores como inteiros
void GerenciadorBancoDados::Comando::inteiro(int posicao, int64_t valor) {
    if (sqlite3_bind_int64(stmt, posicao, static_cast<sqlite3_int64>(valor)) != SQLITE_OK)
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

//extrai o valor da coluna como texto string
std::string GerenciadorBancoDados::Comando::coluna_texto(int posicao) {
    const unsigned char *t = sqlite3_column_text(stmt, posicao);
    if (t == nullptr)
        return "";
    return std::string(reinterpret_cast<const char *>(t), static_cast<size_t>(sqlite3_column_bytes(stmt, posicao)));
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
        // No SQLite, as chaves estrangeiras precisam ser ativadas por conexao.
        // Isso permite ON DELETE CASCADE ao substituir ou excluir um preset.
        executar("PRAGMA foreign_keys = ON;");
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


//gera a tabela dos usuarios com id - usuario - senha - seguindo pequenas travas de seguranca, tabela de usuarios e presets dele, e tabela dos presets
void GerenciadorBancoDados::criar_tabelas() {
    //COLLATE NOCASE: "Ana" e "ana" são o mesmo nome, mas letras com acento sao consideradas diferentes
    //UNIQUE: o próprio banco impede dois usuários com o mesmo nome 
    executar("CREATE TABLE IF NOT EXISTS usuario ("  //se a tabela ainda não existe cria ela 
             "  id INTEGER PRIMARY KEY AUTOINCREMENT," //cria o id alocados nas colunas e usados pra ler elas, AUTOINCREMENT aumenta o valor automatico e faz nunca repetir
             "  nome TEXT NOT NULL UNIQUE COLLATE NOCASE," //coloca o nome, nao pode ser vazio, nao pode ter dois iguais
             "  senha TEXT NOT NULL" //senha nao pode ser vazia 
             ");");

    //um preset pertence a um usuário; o nome não se repete dentro do mesmo usuário
    //ON DELETE CASCADE: se o usuário for apagado, os presets dele são apagados junto
    executar("CREATE TABLE IF NOT EXISTS preset ("
             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
             "  id_usuario INTEGER NOT NULL REFERENCES usuario(id) ON DELETE CASCADE,"
             "  nome TEXT NOT NULL COLLATE NOCASE,"
             "  UNIQUE (id_usuario, nome)"
             ");");

    //cada linha é um filtro da cadeia: "ordem" é a posição dele, "tipo" e "parametros" vêm de get_tipo() e get_parametros()
    //ON DELETE CASCADE: se o preset for apagado, os filtros dele são apagados junto
    executar("CREATE TABLE IF NOT EXISTS preset_filtro ("
             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
             "  id_preset INTEGER NOT NULL REFERENCES preset(id) ON DELETE CASCADE,"
             "  ordem INTEGER NOT NULL,"
             "  tipo TEXT NOT NULL,"
             "  parametros TEXT NOT NULL,"
             "  UNIQUE (id_preset, ordem)"
             ");");
}

//-----------------usuarios--------------------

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

//esse confere com base no nome de usuario
bool GerenciadorBancoDados::existe_usuario(const std::string &nome) {
    Comando buscar(db, "SELECT 1 FROM usuario WHERE nome = ?1;"); //busca a linha correspondente ao nome do usuario
    buscar.texto(1, nome); //coloca o nome de usuario digitado na bind ?1
    return buscar.proxima_linha();  //executa a busca na lista, se existir uma linha com o nome de usuario digitado retorna true 
}

//esse confere com base no id de um usuario ja existente
bool GerenciadorBancoDados::existe_id_usuario(int64_t id_usuario) {
    Comando buscar(db, "SELECT 1 FROM usuario WHERE id = ?1;");
    buscar.inteiro(1, id_usuario);
    return buscar.proxima_linha();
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


//------------------presets------------------

//mesma coisa do existe usuario e existe id usuario, porem olha na tabela dos presets
int64_t GerenciadorBancoDados::buscar_id_preset(int64_t id_usuario, const std::string &nome) {
    Comando buscar(db, "SELECT id FROM preset WHERE id_usuario = ?1 AND nome = ?2;");
    buscar.inteiro(1, id_usuario);
    buscar.texto(2, nome);
    if (!buscar.proxima_linha())
        return 0;
    return buscar.coluna_inteiro(0);
}


bool GerenciadorBancoDados::existe_preset(int64_t id_usuario, const std::string &nome) {
    return buscar_id_preset(id_usuario, nome) != 0;
}

void GerenciadorBancoDados::salvar_preset(int64_t id_usuario, const std::string &nome, const CadeiaFiltros &cadeia) {
    if (nome.empty() || nome.size() > nome_max)
        throw std::invalid_argument("O nome do preset deve ter de 1 a 50 caracteres");
    if (!existe_id_usuario(id_usuario))
        throw ErroBancoDados("usuario inexistente");

    //uma cadeia dentro da cadeia não pode ser salva (a fábrica não sabe recriá-la); confere antes de mexer no banco
    for (uint32_t i = 0; i < cadeia.get_quantidade(); i++) {
        if (cadeia.get_filtro(i)->get_tipo() == "Cadeia")
            throw std::invalid_argument("Nao e possivel salvar uma cadeia que contem outra cadeia");
    }

    //se qualquer passo falhar, o ROLLBACK desfaz tudo e o preset antigo continua intacto
    executar("BEGIN;");
    try {
        {
            //se já existe um preset com esse nome, ele é apagado (os filtros dele vão junto, por causa do CASCADE)
            Comando apagar(db, "DELETE FROM preset WHERE id_usuario = ?1 AND nome = ?2;");
            apagar.inteiro(1, id_usuario);
            apagar.texto(2, nome);
            apagar.proxima_linha();
        }

        int64_t id_preset;
        {
            Comando inserir(db, "INSERT INTO preset (id_usuario, nome) VALUES (?1, ?2);"); //coloca o preset na tabela que liga usuario-presets
            inserir.inteiro(1, id_usuario);
            inserir.texto(2, nome);
            inserir.proxima_linha();
            id_preset = static_cast<int64_t>(sqlite3_last_insert_rowid(db));
        }

        //um registro para cada filtro, guardando a posição (ordem), o nome do tipo e o texto dos parâmetros
        for (uint32_t i = 0; i < cadeia.get_quantidade(); i++) {
            FiltroAudio *filtro = cadeia.get_filtro(i);
            Comando inserir_filtro(db, "INSERT INTO preset_filtro (id_preset, ordem, tipo, parametros) VALUES (?1, ?2, ?3, ?4);");
            inserir_filtro.inteiro(1, id_preset);
            inserir_filtro.inteiro(2, static_cast<int64_t>(i));
            inserir_filtro.texto(3, filtro->get_tipo());
            inserir_filtro.texto(4, filtro->get_parametros());
            inserir_filtro.proxima_linha();
        }

        executar("COMMIT;");
    } catch (...) {
        try {
            executar("ROLLBACK;");
        } catch (...) {
            //se até o ROLLBACK falhar, o erro original é o que importa
        }
        throw;
    }
}



std::unique_ptr<CadeiaFiltros> GerenciadorBancoDados::carregar_preset(int64_t id_usuario, const std::string &nome) {
    int64_t id_preset = buscar_id_preset(id_usuario, nome);
    if (id_preset == 0)
        throw PresetNaoEncontrado(nome);

    std::unique_ptr<CadeiaFiltros> cadeia(new CadeiaFiltros()); //criando a cadeia == preset

    Comando ler(db, "SELECT tipo, parametros FROM preset_filtro WHERE id_preset = ?1 ORDER BY ordem;");
    ler.inteiro(1, id_preset);
    while (ler.proxima_linha()) {
        std::string tipo = ler.coluna_texto(0);
        std::string parametros = ler.coluna_texto(1);
        try {
            //a fábrica recria cada filtro a partir do nome e dos números guardados
            cadeia->adicionar_filtro(FabricaFiltros::criar(tipo, parametros));
        } catch (const std::invalid_argument &e) {
            throw ErroBancoDados("o preset \"" + nome + "\" esta corrompido (" + e.what() + ")");
        }
    }
    return cadeia;
}


std::unique_ptr<std::string[]> GerenciadorBancoDados::listar_presets(int64_t id_usuario, uint32_t &quantidade) {
    Comando contar(db, "SELECT COUNT(*) FROM preset WHERE id_usuario = ?1;");
    contar.inteiro(1, id_usuario);
    contar.proxima_linha();
    quantidade = static_cast<uint32_t>(contar.coluna_inteiro(0));

    std::unique_ptr<std::string[]> nomes(new std::string[quantidade]); 

    Comando listar(db, "SELECT nome FROM preset WHERE id_usuario = ?1 ORDER BY nome COLLATE NOCASE;");
    listar.inteiro(1, id_usuario);
    uint32_t i = 0;
    while (i < quantidade && listar.proxima_linha()) {
        nomes[i] = listar.coluna_texto(0); //vai lendo coluna por coluna pegando o nome dos presets que estao na lista
        i++;
    }
    quantidade = i; //garante que quantidade nunca passa do que foi realmente preenchido
    return nomes; 
}


bool GerenciadorBancoDados::excluir_preset(int64_t id_usuario, const std::string &nome) {
    Comando apagar(db, "DELETE FROM preset WHERE id_usuario = ?1 AND nome = ?2;");
    apagar.inteiro(1, id_usuario);
    apagar.texto(2, nome);
    apagar.proxima_linha();
    return sqlite3_changes(db) > 0;
}