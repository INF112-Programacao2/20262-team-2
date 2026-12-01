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


void GerenciadorBancoDados::Comando::texto(int posicao, const std::string &valor) { //recebe a posicao do parametro e o texto que vai entrar no lugar
    //SQLITE_TRANSIENT: o SQLite faz uma cópia do texto, então "valor" pode ser destruído depois
    //valor.c_str() e valor.size() passam o tamanho correto da string de texto pro sql
    if (sqlite3_bind_text(stmt, posicao, valor.c_str(), static_cast<int>(valor.size()), SQLITE_TRANSIENT) != SQLITE_OK)
        throw ErroBancoDados(std::string("falha ao enviar um valor ao banco: ") + sqlite3_errmsg(db));
}