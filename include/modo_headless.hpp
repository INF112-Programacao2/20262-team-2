#ifndef MODO_HEADLESS_HPP
#define MODO_HEADLESS_HPP

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "cadeia_filtros.hpp"
#include "dados_audio.hpp"
#include "filtro_audio.hpp"
#include "gerenciador_banco_dados.hpp"

// Interpretador e executor de scripts em lote (.txt) para processamento de áudio
// sem interface gráfica. Gerencia o ciclo de vida do áudio em RAM, a cadeia de
// filtros ativa e a sessão opcional com o banco de dados SQLite (usuários e presets).
class ModoHeadless {
public:
    explicit ModoHeadless(const std::string &caminho_script);

    // Retorna o mesmo caminho de banco SQLite utilizado pela GUI (QStandardPaths::AppDataLocation)
    static std::filesystem::path obter_caminho_banco_padrao();

    // Lê e executa todas as linhas do script em sequência.
    // Retorna true se nenhuma falha ocorreu durante a execução.
    bool executar();

private:
    // Controle do arquivo de script e contadores para o relatório final
    std::string caminho_script;
    int sucessos;
    int falhas;

    // Estado do áudio carregado e da cadeia de filtros montada para ele
    // (nomes_filtros mantém os nomes originais do script alinhados aos índices da cadeia)
    std::unique_ptr<DadosAudio> audio_atual;
    std::string caminho_audio_atual;   // arquivo de origem: cada exportar parte de uma copia limpa
    CadeiaFiltros cadeia;
    std::vector<std::string> nomes_filtros;

    // Conexão com o banco SQLite (RAII) e dados da sessão autenticada no script
    std::unique_ptr<GerenciadorBancoDados> banco;
    bool usuario_autenticado;
    int64_t id_usuario_atual;

    // Garante que existe uma conexão aberta; se não houver, conecta ao banco padrão
    bool garantir_banco_aberto(int num_linha);
    
    // Interpreta e executa um único comando do script; retorna false em caso de erro
    bool interpretar_linha(const std::string &linha, int num_linha);

    // Instancia um filtro a partir do nome usado no script (em minúsculo) e seus parâmetros
    std::unique_ptr<FiltroAudio> criar_filtro(const std::string &nome,
                                              const std::vector<double> &parametros);

    // Imprime no terminal o resumo total de filtros aplicados e falhas ocorridas
    void exibir_resumo() const;
};

#endif