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