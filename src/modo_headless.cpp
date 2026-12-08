#include "modo_headless.hpp"
#include "excecoes_banco.hpp"
#include "fabrica_filtros.hpp"
#include "cortador_audio.hpp"
#include "filtro_distorcao.hpp"
#include "filtro_eco.hpp"
#include "filtro_estereo_mono.hpp"
#include "filtro_ganho_canal.hpp"
#include "filtro_limpa_ruido.hpp"
#include "filtro_normalizador_volume.hpp"
#include "filtro_realce_freq.hpp"
#include "filtro_volume.hpp"
#include "gerenciador_arquivo_WAV.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <filesystem>
#include <cstdlib>


// Lê o restante da linha após o comando, ignorando espaços iniciais e removendo
// espaços ou quebras de linha (\r, \n) no final. Preserva espaços internos (útil
// para caminhos de banco ou nomes de presets compostos).
static std::string ler_resto_linha(std::istringstream &iss) {
    std::string texto;
    std::getline(iss >> std::ws, texto);
    while (!texto.empty() && (texto.back() == ' ' || texto.back() == '\t' ||
                              texto.back() == '\r' || texto.back() == '\n')) {
        texto.pop_back();
    }
    return texto;
}

//função que encontra o mesmo banco usado no modo no terminal e na interface grafica -> padronizar mantem os dados salvos em todos os modos de uso
std::filesystem::path ModoHeadless::obter_caminho_banco_padrao() {
    std::filesystem::path base;

#ifdef _WIN32
    if (const char *local_app_data = std::getenv("LOCALAPPDATA");
        local_app_data != nullptr && *local_app_data != '\0') {
        base = local_app_data;
    } else if (const char *app_data = std::getenv("APPDATA");
               app_data != nullptr && *app_data != '\0') {
        base = app_data;
    } else {
        base = std::filesystem::current_path();
    }
#elif defined(__APPLE__)
    if (const char *home = std::getenv("HOME"); home != nullptr && *home != '\0') {
        base = std::filesystem::path(home) / "Library" / "Application Support";
    } else {
        base = std::filesystem::current_path();
    }
#else
    if (const char *xdg = std::getenv("XDG_DATA_HOME"); xdg != nullptr && *xdg != '\0') {
        base = xdg;
    } else if (const char *home = std::getenv("HOME"); home != nullptr && *home != '\0') {
        base = std::filesystem::path(home) / ".local" / "share";
    } else {
        base = std::filesystem::current_path();
    }
#endif

    return base / "INF112" / "Na Escuta" / "na_escuta.sqlite3";
}

ModoHeadless::ModoHeadless(const std::string &caminho_script)
    : caminho_script(caminho_script),
      sucessos(0),
      falhas(0),
      usuario_autenticado(false),
      id_usuario_atual(0) {
}

bool ModoHeadless::garantir_banco_aberto(int num_linha) {
    if (banco != nullptr) {
        return true;
    }

    try {
        std::filesystem::path caminho = obter_caminho_banco_padrao();
        if (!caminho.parent_path().empty()) {
            std::filesystem::create_directories(caminho.parent_path());
        }
        banco = std::make_unique<GerenciadorBancoDados>(caminho.string());
        std::cout << "Banco de dados padrao conectado: " << caminho.string() << std::endl;
        return true;
    } catch (const std::exception &e) {
        std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
        banco.reset();
        usuario_autenticado = false;
        id_usuario_atual = 0;
        falhas++;
        return false;
    }
}

bool ModoHeadless::executar() {
    std::ifstream arquivo(caminho_script);
    if (!arquivo.is_open()) {
        std::cerr << "Erro: nao foi possivel abrir o script: " << caminho_script << std::endl;
        return false;
    }

    // Processa o script linha a linha, mantendo o número da linha para mensagens de erro
    std::string linha;
    int num_linha = 0;
    while (std::getline(arquivo, linha)) {
        ++num_linha;
        interpretar_linha(linha, num_linha);
    }

    arquivo.close();
    exibir_resumo();
    return falhas == 0;
}

bool ModoHeadless::interpretar_linha(const std::string &linha, int num_linha) {
    std::istringstream iss(linha);
    std::string comando;

    // Ignora linhas em branco e comentários iniciados com '#'
    if (!(iss >> comando) || comando[0] == '#') {
        return true;
    }

    // ---------------- Comandos de banco de dados e sessão ----------------

    // Abre (ou cria) o arquivo SQLite indicado; aceita ":memory:" para banco em RAM
    if (comando == "banco") {
        std::string caminho_banco = ler_resto_linha(iss);
        if (caminho_banco.empty()) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o caminho do banco de dados." << std::endl;
            falhas++;
            return false;
        }

       try {
            if (caminho_banco == "padrao" || caminho_banco == "padrão") {
                caminho_banco = obter_caminho_banco_padrao().string();
            }

            if (caminho_banco != ":memory:") {
                std::filesystem::path pasta = std::filesystem::path(caminho_banco).parent_path();
                if (!pasta.empty()) {
                    std::filesystem::create_directories(pasta);
                }
            }

            banco = std::make_unique<GerenciadorBancoDados>(caminho_banco);
            // Ao trocar de banco, encerra qualquer sessão anterior
            usuario_autenticado = false;
            id_usuario_atual = 0;
            std::cout << "Banco de dados conectado: " << caminho_banco << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            banco.reset();
            usuario_autenticado = false;
            id_usuario_atual = 0;
            falhas++;
            return false;
        }
    }

    // Registra um novo usuário no banco conectado (1 a 50 caracteres para nome e senha)
    if (comando == "cadastrar_usuario") {
        std::string nome_usuario, senha;
        if (!(iss >> nome_usuario >> senha)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": uso esperado: cadastrar_usuario <usuario> <senha>" << std::endl;
            falhas++;
            return false;
        }

        if (!garantir_banco_aberto(num_linha)) {
            return false;
        }

        try {
            int64_t novo_id = banco->cadastrar_usuario(nome_usuario, senha);
            std::cout << "Usuario cadastrado: " << nome_usuario
                      << " (id=" << novo_id << ")" << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    // Autentica o usuário e guarda seu ID para os comandos de preset
    if (comando == "login") {
        std::string nome_usuario, senha;
        if (!(iss >> nome_usuario >> senha)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": uso esperado: login <usuario> <senha>" << std::endl;
            falhas++;
            return false;
        }

        if (!garantir_banco_aberto(num_linha)) {
            return false;
        }

        try {
            id_usuario_atual = banco->autenticar(nome_usuario, senha);
            usuario_autenticado = true;
            std::cout << "Login realizado: " << nome_usuario << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            usuario_autenticado = false;
            id_usuario_atual = 0;
            falhas++;
            return false;
        }
    }

    // ---------------- Comandos de gerenciamento de presets ----------------

    // Persiste a cadeia de filtros atual como um preset do usuário autenticado
    if (comando == "salvar_preset") {
        std::string nome_preset = ler_resto_linha(iss);
        if (nome_preset.empty()) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o nome do preset para salvar." << std::endl;
            falhas++;
            return false;
        }

        if (banco == nullptr || !usuario_autenticado) {
            std::cerr << "Erro na linha " << num_linha
                      << ": e preciso abrir o banco e fazer login antes de salvar preset." << std::endl;
            falhas++;
            return false;
        }

        try {
            banco->salvar_preset(id_usuario_atual, nome_preset, cadeia);
            std::cout << "Preset salvo: " << nome_preset
                      << " (" << cadeia.get_quantidade() << " filtro(s))" << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    // Substitui a cadeia de filtros ativa pelos filtros salvos no preset escolhido
    if (comando == "carregar_preset") {
        std::string nome_preset = ler_resto_linha(iss);
        if (nome_preset.empty()) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o nome do preset para carregar." << std::endl;
            falhas++;
            return false;
        }

        if (banco == nullptr || !usuario_autenticado) {
            std::cerr << "Erro na linha " << num_linha
                      << ": e preciso abrir o banco e fazer login antes de carregar preset." << std::endl;
            falhas++;
            return false;
        }

        try {
            std::unique_ptr<CadeiaFiltros> preset = banco->carregar_preset(id_usuario_atual, nome_preset);
            uint32_t qtd = preset->get_quantidade();

            // Reconstrói todos os filtros em buffers temporários antes de limpar a cadeia atual.
            // Assim, se algum filtro falhar na fábrica, a cadeia anterior permanece intacta.
            std::vector<std::unique_ptr<FiltroAudio>> novos_filtros;
            std::vector<std::string> novos_nomes;
            novos_filtros.reserve(qtd);
            novos_nomes.reserve(qtd);

            for (uint32_t i = 0; i < qtd; ++i) {
                FiltroAudio *f = preset->get_filtro(i);
                std::string tipo = f->get_tipo();
                novos_filtros.push_back(FabricaFiltros::criar(tipo, f->get_parametros()));
                novos_nomes.push_back(tipo);
            }

            // Substitui a cadeia ativa pelos filtros reconstruídos do preset
            cadeia.limpar();
            nomes_filtros.clear();

            for (uint32_t i = 0; i < qtd; ++i) {
                cadeia.adicionar_filtro(std::move(novos_filtros[i]));
                nomes_filtros.push_back(std::move(novos_nomes[i]));
            }

            std::cout << "Preset carregado: " << nome_preset
                      << " (" << qtd << " filtro(s))" << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    // Lista no terminal os presets salvos do usuário autenticado (em ordem alfabética)
    if (comando == "listar_presets") {
        if (banco == nullptr || !usuario_autenticado) {
            std::cerr << "Erro na linha " << num_linha
                      << ": e preciso abrir o banco e fazer login antes de listar presets." << std::endl;
            falhas++;
            return false;
        }

        try {
            uint32_t qtd = 0;
            std::unique_ptr<std::string[]> lista = banco->listar_presets(id_usuario_atual, qtd);
            std::cout << "Presets disponiveis (" << qtd << "):";
            if (qtd == 0) {
                std::cout << " nenhum";
            } else {
                for (uint32_t i = 0; i < qtd; ++i) {
                    std::cout << (i == 0 ? " " : ", ") << lista[i];
                }
            }
            std::cout << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    // Remove um preset do usuário autenticado (emite aviso se o preset não existir)
    if (comando == "excluir_preset") {
        std::string nome_preset = ler_resto_linha(iss);
        if (nome_preset.empty()) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o nome do preset para excluir." << std::endl;
            falhas++;
            return false;
        }

        if (banco == nullptr || !usuario_autenticado) {
            std::cerr << "Erro na linha " << num_linha
                      << ": e preciso abrir o banco e fazer login antes de excluir preset." << std::endl;
            falhas++;
            return false;
        }

        try {
            if (banco->excluir_preset(id_usuario_atual, nome_preset)) {
                std::cout << "Preset excluido: " << nome_preset << std::endl;
            } else {
                std::cout << "Aviso na linha " << num_linha
                          << ": preset '" << nome_preset << "' nao existia." << std::endl;
            }
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    // ---------------- Comandos de áudio e processamento em lote ----------------

    // Carrega um arquivo WAV para a RAM e zera a cadeia de filtros anterior
    if (comando == "carregar") {
        std::string caminho;
        if (!(iss >> caminho)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o caminho do arquivo para carregar." << std::endl;
            falhas++;
            return false;
        }

        try {
            audio_atual = GerenciadorArquivoWav::carregar(caminho);
            caminho_audio_atual = caminho;
            cadeia.limpar();
            nomes_filtros.clear();
            std::cout << "Arquivo carregado: " << caminho << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            audio_atual.reset();
            caminho_audio_atual.clear();
            falhas++;
            return false;
        }
    }

    // Instancia um filtro com seus parâmetros numéricos e o enfileira na cadeia ativa
    if (comando == "filtro") {
        std::string nome_filtro;
        if (!(iss >> nome_filtro)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o nome do filtro." << std::endl;
            falhas++;
            return false;
        }

        std::vector<double> parametros;
        double valor;
        while (iss >> valor) {
            parametros.push_back(valor);
        }

        // Se a leitura parou antes do fim da linha, havia algum token não numérico
        if (!iss.eof()) {
            std::cerr << "Erro na linha " << num_linha
                      << ": falha no filtro '" << nome_filtro
                      << "' (parametro invalido)." << std::endl;
            falhas++;
            return false;
        }

        try {
            std::unique_ptr<FiltroAudio> filtro = criar_filtro(nome_filtro, parametros);
            if (filtro == nullptr) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha no filtro '" << nome_filtro << "'." << std::endl;
                falhas++;
                return false;
            }

            if (!cadeia.adicionar_filtro(std::move(filtro))) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha ao adicionar o filtro '" << nome_filtro
                          << "' na cadeia." << std::endl;
                falhas++;
                return false;
            }

            nomes_filtros.push_back(nome_filtro);
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha
                      << ": falha no filtro '" << nome_filtro
                      << "' -> " << e.what() << std::endl;
            falhas++;
            return false;
        }
    }

    // Aplica todos os filtros enfileirados ao áudio atual, grava o WAV de saída e limpa a cadeia
    if (comando == "exportar") {
        std::string caminho;
        if (!(iss >> caminho)) {
            std::cerr << "Erro na linha " << num_linha
                      << ": faltou informar o caminho de saida para exportar." << std::endl;
            falhas++;
            return false;
        }

        // Verifica a flag opcional 'sobrescrever'
        bool sobrescrever = false;
        std::string opcao;
        if (iss >> opcao) {
            if (opcao == "sobrescrever") {
                sobrescrever = true;
            } else {
                std::cerr << "Erro na linha " << num_linha
                          << ": opcao invalida em exportar '" << opcao << "'." << std::endl;
                falhas++;
                return false;
            }
        }

        if (audio_atual == nullptr) {
            std::cerr << "Erro na linha " << num_linha
                      << ": nenhum audio foi carregado antes de exportar." << std::endl;
            falhas++;
            return false;
        }

        // Trabalha numa copia recem-lida do disco: exportacoes seguidas nao acumulam filtros
        std::unique_ptr<DadosAudio> audio_saida;
        try {
            audio_saida = GerenciadorArquivoWav::carregar(caminho_audio_atual);
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            falhas++;
            return false;
        }

        // Executa filtro por filtro para contabilizar sucessos e falhas individualmente
        uint32_t qtd_filtros = cadeia.get_quantidade();
        int aplicados_neste_audio = 0;
        bool filtro_falhou = false;

        for (uint32_t i = 0; i < qtd_filtros; ++i) {
            FiltroAudio *f = cadeia.get_filtro(i);
            std::string nome_atual = nomes_filtros[i];

            if (f == nullptr) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha ao aplicar o filtro '" << nome_atual
                          << "' (ponteiro nulo)." << std::endl;
                falhas++;
                continue;
            }

            try {
                f->processar(*audio_saida);
                sucessos++;
                aplicados_neste_audio++;
            } catch (const std::exception &e) {
                std::cerr << "Erro na linha " << num_linha
                          << ": falha ao aplicar o filtro '" << nome_atual
                          << "' -> " << e.what() << std::endl;
                falhas++;
                filtro_falhou = true;
                break;   // nao continua a cadeia: o audio ficaria parcialmente processado
            }
        }

        // Se algum filtro falhou, nada e exportado (evita gravar um audio meio processado)
        if (filtro_falhou) {
            std::cerr << "Erro na linha " << num_linha
                      << ": exportacao cancelada, pois a cadeia nao foi aplicada por completo." << std::endl;
            cadeia.limpar();
            nomes_filtros.clear();
            return false;
        }

        // Grava o resultado no disco e reinicia a cadeia para o próximo comando do script
        try {
            GerenciadorArquivoWav::exportar(caminho, *audio_saida, sobrescrever);
            cadeia.limpar();
            nomes_filtros.clear();

            std::cout << "Arquivo exportado: " << caminho
                      << " (" << aplicados_neste_audio << " filtro(s) aplicado(s))" << std::endl;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Erro na linha " << num_linha << ": " << e.what() << std::endl;
            cadeia.limpar();
            nomes_filtros.clear();
            falhas++;
            return false;
        }
    }

    std::cerr << "Erro na linha " << num_linha
              << ": comando desconhecido '" << comando << "'." << std::endl;
    falhas++;
    return false;
}

// Mapeia o nome textual de cada filtro do script para o respectivo construtor,
// validando a quantidade de argumentos informados.
std::unique_ptr<FiltroAudio> ModoHeadless::criar_filtro(const std::string &nome,
                                                        const std::vector<double> &parametros) {
    if (nome == "volume") {
        if (parametros.size() != 1) {
            std::cerr << "Uso esperado: filtro volume <multiplicador>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(new FiltroVolume(parametros[0]));
    }

    if (nome == "distorcao" || nome == "distorção") {
        if (parametros.size() != 3) {
            std::cerr << "Uso esperado: filtro distorcao <drive> <limite> <reducao>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(
            new FiltroDistorcao(parametros[0], parametros[1], parametros[2]));
    }

    if (nome == "limpa_ruido") {
        if (parametros.empty()) {
            return std::unique_ptr<FiltroAudio>(new FiltroLimpaRuido());
        }
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroLimpaRuido(parametros[0], parametros[1]));
        }
        std::cerr << "Uso esperado: filtro limpa_ruido [corte_grave_hz corte_agudo_hz]" << std::endl;
        return nullptr;
    }

    if (nome == "realce_frec" || nome == "realce_freq") {
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroRealceFreq(parametros[0], parametros[1]));
        }
        if (parametros.size() == 3) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroRealceFreq(parametros[0], parametros[1], parametros[2]));
        }
        std::cerr << "Uso esperado: filtro realce_frec <freq_central> <ganho_db> [largura_faixa]" << std::endl;
        return nullptr;
    }

    if (nome == "eco") {
        if (parametros.size() != 2) {
            std::cerr << "Uso esperado: filtro eco <atraso_ms> <repeticao>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(
            new FiltroEco(parametros[0], parametros[1]));
    }

    if (nome == "estereo_mono") {
        if (!parametros.empty()) {
            std::cerr << "Uso esperado: filtro estereo_mono (sem parametros)" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(new FiltroEstereoMono());
    }

    if (nome == "ganho_canal") {
        if (parametros.size() != 2) {
            std::cerr << "Uso esperado: filtro ganho_canal <ganho_esquerdo_db> <ganho_direito_db>" << std::endl;
            return nullptr;
        }
        return std::unique_ptr<FiltroAudio>(
            new FiltroGanhoCanal(parametros[0], parametros[1]));
    }

    if (nome == "normalizador") {
        if (parametros.empty()) {
            return std::unique_ptr<FiltroAudio>(new FiltroNormalizador());
        }
        if (parametros.size() == 1) {
            return std::unique_ptr<FiltroAudio>(new FiltroNormalizador(parametros[0]));
        }
        if (parametros.size() == 2) {
            return std::unique_ptr<FiltroAudio>(
                new FiltroNormalizador(parametros[0], parametros[1]));
        }
        std::cerr << "Uso esperado: filtro normalizador [alvo] [ganho_max_db]" << std::endl;
        return nullptr;
    }

   if (nome == "cortador") {
        if (parametros.size() == 1 || parametros.size() == 2) {
            return FabricaFiltros::criar("Cortador", parametros.data(),
                                         static_cast<uint32_t>(parametros.size()));
        }
        std::cerr << "Uso esperado: filtro cortador <inicio_ms> [fim_ms]" << std::endl;
        return nullptr;
    }

    std::cerr << "Filtro desconhecido: " << nome << std::endl;
    return nullptr;
}

void ModoHeadless::exibir_resumo() const {
    std::cout << "Resumo: " << sucessos << " filtro(s) aplicado(s) com sucesso, "
              << falhas << " falha(s)." << std::endl;
}