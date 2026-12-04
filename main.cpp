// Uso: ./processador_audio                         -> modo interativo no terminal
//      ./processador_audio --headless <script.txt> -> processamento em lote via script
//      ./processador_audio <entrada.wav> [saida.wav] -> processamento rápido direto

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <stdexcept>

#include "cadeia_filtros.hpp"
#include "fabrica_filtros.hpp"
#include "gerenciador_arquivo_WAV.hpp"
#include "gerenciador_banco_dados.hpp"
#include "modo_headless.hpp"

// Retorna o mesmo caminho de banco SQLite utilizado pela GUI (QStandardPaths::AppDataLocation)
static std::filesystem::path obter_caminho_banco() {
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

// Lê uma linha inteira do terminal (evita problemas de '\n' sobrando no buffer)
static std::string ler_linha(const std::string &prompt) {
    std::cout << prompt;
    std::string linha;
    if (!std::getline(std::cin, linha)) {
        std::cout << "\nEncerrando programa." << std::endl;
        std::exit(0);
    }
    while (!linha.empty() && (linha.front() == ' ' || linha.front() == '\t')) {
        linha.erase(linha.begin());
    }
    while (!linha.empty() && (linha.back() == ' ' || linha.back() == '\t' ||
                              linha.back() == '\r' || linha.back() == '\n')) {
        linha.pop_back();
    }
    return linha;
}

// Lê um número inteiro dentro de um intervalo fechado [min_op, max_op]
static int ler_opcao(const std::string &prompt, int min_op, int max_op) {
    while (true) {
        std::string texto = ler_linha(prompt);
        try {
            size_t pos = 0;
            int valor = std::stoi(texto, &pos);
            if (pos == texto.size() && valor >= min_op && valor <= max_op) {
                return valor;
            }
        } catch (...) {
        }
        std::cout << "Opcao invalida. Digite um numero entre "
                  << min_op << " e " << max_op << "." << std::endl;
    }
}

// Lê um número decimal (aceita tanto ponto quanto vírgula como separador)
static double ler_double(const std::string &prompt) {
    while (true) {
        std::string texto = ler_linha(prompt);
        std::replace(texto.begin(), texto.end(), ',', '.');
        try {
            size_t pos = 0;
            double valor = std::stod(texto, &pos);
            if (pos == texto.size()) {
                return valor;
            }
        } catch (...) {
        }
        std::cout << "Valor invalido. Digite um numero valido." << std::endl;
    }
}

// Lê um número decimal opcional (pressionar Enter deixa como não informado)
static double ler_double_opcional(const std::string &prompt, bool &informado) {
    while (true) {
        std::string texto = ler_linha(prompt);
        if (texto.empty()) {
            informado = false;
            return 0.0;
        }
        std::replace(texto.begin(), texto.end(), ',', '.');
        try {
            size_t pos = 0;
            double valor = std::stod(texto, &pos);
            if (pos == texto.size()) {
                informado = true;
                return valor;
            }
        } catch (...) {
        }
        std::cout << "Valor invalido. Digite um numero ou pressione Enter para pular." << std::endl;
    }
}

// Lê resposta booleana (s/n)
static bool ler_sim_nao(const std::string &prompt) {
    while (true) {
        std::string resp = ler_linha(prompt);
        for (char &c : resp) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        if (resp == "s" || resp == "sim") {
            return true;
        }
        if (resp == "n" || resp == "nao" || resp == "não") {
            return false;
        }
        std::cout << "Responda com 's' (sim) ou 'n' (nao)." << std::endl;
    }
}

// Exibe os filtros atualmente enfileirados na cadeia
static void exibir_cadeia(const CadeiaFiltros &cadeia) {
    uint32_t qtd = cadeia.get_quantidade();
    std::cout << "\n--- Cadeia de Filtros Atual (" << qtd << ") ---" << std::endl;
    if (qtd == 0) {
        std::cout << "  (nenhum filtro adicionado)" << std::endl;
        return;
    }
    for (uint32_t i = 0; i < qtd; ++i) {
        FiltroAudio *f = cadeia.get_filtro(i);
        std::cout << "  " << (i + 1) << ". " << f->get_tipo()
                  << " (" << f->get_parametros() << ")" << std::endl;
    }
}

// Guia o usuário na escolha de um filtro e na digitação dos seus parâmetros
static std::unique_ptr<FiltroAudio> escolher_filtro_interativo() {
    std::cout << "\nEscolha o filtro para adicionar:\n"
              << "  1. Volume (multiplicador de ganho)\n"
              << "  2. Distorcao (drive, limite, reducao)\n"
              << "  3. Limpa Ruido (passa-faixa: corte grave e agudo em Hz)\n"
              << "  4. Realce de Frequencia (frequencia central, ganho dB, largura opcional)\n"
              << "  5. Eco (atraso em ms e fator de repeticao)\n"
              << "  6. Estereo para Mono\n"
              << "  7. Ganho por Canal (ganho esquerdo dB e direito dB)\n"
              << "  8. Normalizador de Volume (alvo e ganho maximo dB)\n"
              << "  0. Voltar\n";

    int opcao = ler_opcao("Opcao: ", 0, 8);
    if (opcao == 0) {
        return nullptr;
    }

    try {
        switch (opcao) {
            case 1: {
                double mult = ler_double("Multiplicador de volume (ex: 1.5): ");
                double p[] = {mult};
                return FabricaFiltros::criar("Volume", p, 1);
            }
            case 2: {
                double drive = ler_double("Drive (ex: 15.0): ");
                double limite = ler_double("Limite (ex: 0.25): ");
                double reducao = ler_double("Reducao (ex: 0.5): ");
                double p[] = {drive, limite, reducao};
                return FabricaFiltros::criar("Distorcao", p, 3);
            }
            case 3: {
                double grave = ler_double("Corte grave em Hz (ex: 80): ");
                double agudo = ler_double("Corte agudo em Hz (ex: 8000): ");
                double p[] = {grave, agudo};
                return FabricaFiltros::criar("LimpaRuido", p, 2);
            }
            case 4: {
                double freq = ler_double("Frequencia central em Hz (ex: 2500): ");
                double ganho = ler_double("Ganho em dB (ex: 6.0): ");
                bool tem_largura = false;
                double largura = ler_double_opcional("Largura de faixa (Enter para padrao): ", tem_largura);
                if (tem_largura) {
                    double p[] = {freq, ganho, largura};
                    return FabricaFiltros::criar("RealceFrequencia", p, 3);
                }
                double p[] = {freq, ganho};
                return FabricaFiltros::criar("RealceFrequencia", p, 2);
            }
            case 5: {
                double atraso = ler_double("Atraso em ms (ex: 400): ");
                double repeticao = ler_double("Repeticao (0.0 a < 1.0, ex: 0.5): ");
                double p[] = {atraso, repeticao};
                return FabricaFiltros::criar("Eco", p, 2);
            }
            case 6: {
                return FabricaFiltros::criar("EstereoMono", nullptr, 0);
            }
            case 7: {
                double esq = ler_double("Ganho canal esquerdo em dB (ex: 3.0): ");
                double dir = ler_double("Ganho canal direito em dB (ex: -3.0): ");
                double p[] = {esq, dir};
                return FabricaFiltros::criar("GanhoCanal", p, 2);
            }
            case 8: {
                double alvo = ler_double("Nivel alvo (0.0 a 1.0, ex: 0.9): ");
                double ganho_max = ler_double("Ganho maximo em dB (ex: 12.0): ");
                double p[] = {alvo, ganho_max};
                return FabricaFiltros::criar("Normalizador", p, 2);
            }
            default:
                return nullptr;
        }
    } catch (const std::exception &e) {
        std::cout << "Erro ao configurar filtro: " << e.what() << std::endl;
        return nullptr;
    }
}

// Configura ou remove o recorte de trecho (aplicado antes da cadeia, fora dos presets)
static void configurar_recorte(bool &usar_corte,
                               double &corte_inicio,
                               bool &corte_tem_fim,
                               double &corte_fim) {
    if (usar_corte) {
        std::cout << "\nRecorte atual: inicio = " << corte_inicio << " ms";
        if (corte_tem_fim) {
            std::cout << ", fim = " << corte_fim << " ms";
        } else {
            std::cout << ", ate o fim";
        }
        std::cout << "\n  1. Alterar recorte\n"
                  << "  2. Remover recorte\n"
                  << "  0. Voltar\n";

        int op = ler_opcao("Opcao: ", 0, 2);
        if (op == 0) {
            return;
        }
        if (op == 2) {
            usar_corte = false;
            corte_inicio = 0.0;
            corte_tem_fim = false;
            corte_fim = 0.0;
            std::cout << "Recorte removido." << std::endl;
            return;
        }
    }

    double inicio = ler_double("Inicio do corte em ms (ex: 500): ");
    bool tem_fim = false;
    double fim = ler_double_opcional("Fim do corte em ms (Enter para ir ate o fim): ", tem_fim);

    try {
        std::unique_ptr<FiltroAudio> validacao;
        if (tem_fim) {
            double p[] = {inicio, fim};
            validacao = FabricaFiltros::criar("Cortador", p, 2);
        } else {
            double p[] = {inicio};
            validacao = FabricaFiltros::criar("Cortador", p, 1);
        }
        if (!validacao) {
            std::cout << "Nao foi possivel configurar o recorte." << std::endl;
            return;
        }

        usar_corte = true;
        corte_inicio = inicio;
        corte_tem_fim = tem_fim;
        corte_fim = fim;
        std::cout << "Recorte configurado (sera aplicado antes da cadeia e nao entra nos presets)."
                  << std::endl;
    } catch (const std::exception &e) {
        std::cout << "Recorte invalido: " << e.what() << std::endl;
    }
}

// Fluxo inicial de login, cadasdtro no SQLite ou entrada como visitante
static void configurar_sessao(std::unique_ptr<GerenciadorBancoDados> &banco,
                       bool &logado,
                       int64_t &id_usuario,
                       std::string &nome_usuario) {

    while (true) {
        std::cout << "\n=== Acesso ao Sistema ===\n"
                  << "  1. Fazer login\n"
                  << "  2. Cadastrar novo usuario\n"
                  << "  3. Entrar como visitante (sem salvar/carregar presets)\n"
                  << "  0. Sair\n";

        int op = ler_opcao("Opcao: ", 0, 3);
        if (op == 0) {
            std::exit(0);
        }
        if (op == 3) {
            logado = false;
            id_usuario = 0;
            nome_usuario = "Visitante";
            std::cout << "Entrando como visitante." << std::endl;
            return;
        }

        try {
            if (banco == nullptr) {
                std::filesystem::path caminho_banco = obter_caminho_banco();
                std::filesystem::create_directories(caminho_banco.parent_path());
                banco = std::make_unique<GerenciadorBancoDados>(caminho_banco.string());
            }

            std::string usuario = ler_linha("Usuario: ");
            std::string senha = ler_linha("Senha: ");

            if (op == 1) {
                id_usuario = banco->autenticar(usuario, senha);
                logado = true;
                nome_usuario = usuario;
                std::cout << "Login realizado com sucesso! Bem-vindo, " << nome_usuario << "." << std::endl;
                return;
            } else {
                id_usuario = banco->cadastrar_usuario(usuario, senha);
                logado = true;
                nome_usuario = usuario;
                std::cout << "Usuario '" << nome_usuario << "' cadastrado e autenticado (id="
                          << id_usuario << ")." << std::endl;
                return;
            }
        } catch (const std::exception &e) {
            std::cout << "Erro: " << e.what() << std::endl;
        }
    }
}


static void executar_modo_interativo() {
    std::cout << "----------------------------------------\n"
              << " *** PROCESSADOR DE AUDIO WAV (CLI) *** \n"
              << "----------------------------------------\n";

    std::unique_ptr<GerenciadorBancoDados> banco;
    bool logado = false;
    int64_t id_usuario = 0;
    std::string nome_usuario;

    configurar_sessao(banco, logado, id_usuario, nome_usuario);

    std::unique_ptr<DadosAudio> audio;
    std::string caminho_entrada;
    std::unique_ptr<CadeiaFiltros> cadeia = std::make_unique<CadeiaFiltros>();

    bool usar_corte = false;
    double corte_inicio = 0.0;
    bool corte_tem_fim = false;
    double corte_fim = 0.0;

    while (true) {
        std::cout << "\n========================================\n"
                  << "Sessao: " << nome_usuario
                  << " | Audio: " << (audio ? caminho_entrada : "(nenhum carregado)")
                  << " | Filtros na fila: " << cadeia->get_quantidade();

        if (usar_corte) {
            std::cout << " | Recorte: " << corte_inicio << " ms -> "
                      << (corte_tem_fim ? std::to_string(corte_fim) + " ms" : "fim");
        }

        std::cout << "\n----------------------------------------\n"
                  << "  1. Carregar arquivo WAV de entrada\n"
                  << "  2. Adicionar filtro (encadear)\n"
                  << "  3. Ver cadeia de filtros atual\n"
                  << "  4. Limpar cadeia de filtros\n"
                  << "  5. Configurar/remover recorte (fora da cadeia)\n"
                  << "  6. Aplicar recorte/filtros e exportar WAV de saida\n";

        if (logado) {
            std::cout << "  7. Salvar cadeia atual como preset\n"
                      << "  8. Carregar preset salvo\n"
                      << "  9. Excluir preset salvo\n";
        }
        std::cout << "  0. Sair\n";

        int max_opcao = logado ? 9 : 6;
        int op = ler_opcao("Escolha uma acao: ", 0, max_opcao);

        if (op == 0) {
            std::cout << "Encerrando processador de audio." << std::endl;
            break;
        }

        // 1. Carregar WAV
        if (op == 1) {
            std::string caminho = ler_linha("Caminho do arquivo WAV de entrada (ex: data/entrada.wav): ");
            try {
                audio = GerenciadorArquivoWav::carregar(caminho);
                caminho_entrada = caminho;

                if (usar_corte) {
                    usar_corte = false;
                    corte_inicio = 0.0;
                    corte_tem_fim = false;
                    corte_fim = 0.0;
                    std::cout << "Recorte anterior removido para o novo audio." << std::endl;
                }

                double duracao_s = 0.0;
                if (audio->get_num_canais() > 0 && audio->get_sample_rate() > 0) {
                    uint64_t frames = audio->get_num_amostras() / audio->get_num_canais();
                    duracao_s = static_cast<double>(frames) / static_cast<double>(audio->get_sample_rate());
                }
                std::cout << "Audio carregado com sucesso!\n"
                          << "  Canais: " << audio->get_num_canais()
                          << " | Taxa: " << audio->get_sample_rate() << " Hz"
                          << " | Amostras: " << audio->get_num_amostras()
                          << " | Duracao: " << duracao_s << " s" << std::endl;
            } catch (const std::exception &e) {
                std::cout << "Falha ao carregar WAV: " << e.what() << std::endl;
            }
        }

        // 2. Adicionar / encadear filtros
        else if (op == 2) {
            do {
                std::unique_ptr<FiltroAudio> filtro = escolher_filtro_interativo();
                if (filtro != nullptr) {
                    std::string tipo = filtro->get_tipo();
                    if (cadeia->adicionar_filtro(std::move(filtro))) {
                        std::cout << "Filtro '" << tipo << "' adicionado a cadeia." << std::endl;
                    } else {
                        std::cout << "Nao foi possivel adicionar o filtro na cadeia." << std::endl;
                    }
                }
                exibir_cadeia(*cadeia);
            } while (ler_sim_nao("Deseja encadear mais um filtro? (s/n): "));
        }

        // 3. Ver cadeia atual
        else if (op == 3) {
            exibir_cadeia(*cadeia);
        }

        // 4. Limpar cadeia
        else if (op == 4) {
            cadeia->limpar();
            std::cout << "Cadeia de filtros esvaziada." << std::endl;
        }

        // 5. Configurar/remover recorte
        else if (op == 5) {
            configurar_recorte(usar_corte, corte_inicio, corte_tem_fim, corte_fim);
        }

        // 6. Processar e exportar (sem alterar o áudio original carregado)
        else if (op == 6) {
            if (audio == nullptr) {
                std::cout << "Carregue um arquivo WAV de entrada primeiro (opcao 1)." << std::endl;
                continue;
            }
            if (cadeia->get_quantidade() == 0 && !usar_corte) {
                if (!ler_sim_nao("Nenhum filtro ou recorte configurado. Deseja exportar uma copia sem alteracoes? (s/n): ")) {
                    continue;
                }
            }

            std::string saida = ler_linha("Caminho do arquivo WAV de saida (ex: data/saida/resultado.wav): ");
            if (saida.empty()) {
                std::cout << "Caminho de saida vazio. Exportacao cancelada." << std::endl;
                continue;
            }

            bool sobrescrever = false;
            if (std::filesystem::exists(saida)) {
                sobrescrever = ler_sim_nao("O arquivo '" + saida + "' ja existe. Deseja sobrescrever? (s/n): ");
                if (!sobrescrever) {
                    std::cout << "Exportacao cancelada para nao sobrescrever o arquivo." << std::endl;
                    continue;
                }
            }

            try {
                std::filesystem::path pasta = std::filesystem::path(saida).parent_path();
                if (!pasta.empty()) {
                    std::filesystem::create_directories(pasta);
                }

                std::unique_ptr<DadosAudio> audio_saida = GerenciadorArquivoWav::carregar(caminho_entrada);

                if (usar_corte) {
                    CadeiaFiltros cadeia_corte;
                    if (corte_tem_fim) {
                        double p[] = {corte_inicio, corte_fim};
                        cadeia_corte.adicionar_filtro(FabricaFiltros::criar("Cortador", p, 2));
                    } else {
                        double p[] = {corte_inicio};
                        cadeia_corte.adicionar_filtro(FabricaFiltros::criar("Cortador", p, 1));
                    }
                    cadeia_corte.processar(*audio_saida);
                }

                cadeia->processar(*audio_saida);
                GerenciadorArquivoWav::exportar(saida, *audio_saida, sobrescrever);
                std::cout << "Arquivo exportado com sucesso para: " << saida << std::endl;

                if (cadeia->get_quantidade() > 0 &&
                    ler_sim_nao("Deseja limpar a cadeia de filtros agora? (s/n): ")) {
                    cadeia->limpar();
                }
            } catch (const std::exception &e) {
                std::cout << "Erro durante o processamento/exportacao: " << e.what() << std::endl;
            }
        }

        // 7. Salvar preset (apenas se estiver logado)
        else if (op == 7 && logado) {
            if (cadeia->get_quantidade() == 0) {
                std::cout << "A cadeia esta vazia. Adicione pelo menos um filtro antes de salvar." << std::endl;
                continue;
            }
            if (usar_corte) {
                std::cout << "Aviso: o recorte configurado nao e salvo no preset (apenas os filtros da cadeia)."
                          << std::endl;
            }
            std::string nome_preset = ler_linha("Nome do preset para salvar: ");
            try {
                banco->salvar_preset(id_usuario, nome_preset, *cadeia);
                std::cout << "Preset '" << nome_preset << "' salvo com sucesso!" << std::endl;
            } catch (const std::exception &e) {
                std::cout << "Erro ao salvar preset: " << e.what() << std::endl;
            }
        }

        // 8. Carregar preset (apenas se estiver logado)
        else if (op == 8 && logado) {
            try {
                uint32_t qtd_presets = 0;
                std::unique_ptr<std::string[]> lista = banco->listar_presets(id_usuario, qtd_presets);
                if (qtd_presets == 0) {
                    std::cout << "Voce ainda nao possui presets salvos." << std::endl;
                    continue;
                }

                std::cout << "\nPresets disponiveis:\n";
                for (uint32_t i = 0; i < qtd_presets; ++i) {
                    std::cout << "  " << (i + 1) << ". " << lista[i] << "\n";
                }
                std::cout << "  0. Cancelar\n";

                int escolha = ler_opcao("Escolha o preset: ", 0, static_cast<int>(qtd_presets));
                if (escolha == 0) {
                    continue;
                }

                std::string nome_escolhido = lista[escolha - 1];
                std::unique_ptr<CadeiaFiltros> preset = banco->carregar_preset(id_usuario, nome_escolhido);
                if (!preset) {
                    std::cout << "Nao foi possivel carregar o preset '" << nome_escolhido << "'." << std::endl;
                    continue;
                }

                cadeia = std::move(preset);
                std::cout << "Preset '" << nome_escolhido << "' carregado!" << std::endl;
                exibir_cadeia(*cadeia);
            } catch (const std::exception &e) {
                std::cout << "Erro ao carregar preset: " << e.what() << std::endl;
            }
        }

        // 9. Excluir preset (apenas se estiver logado)
        else if (op == 9 && logado) {
            try {
                uint32_t qtd_presets = 0;
                std::unique_ptr<std::string[]> lista = banco->listar_presets(id_usuario, qtd_presets);
                if (qtd_presets == 0) {
                    std::cout << "Voce ainda nao possui presets salvos." << std::endl;
                    continue;
                }

                std::cout << "\nPresets disponiveis para excluir:\n";
                for (uint32_t i = 0; i < qtd_presets; ++i) {
                    std::cout << "  " << (i + 1) << ". " << lista[i] << "\n";
                }
                std::cout << "  0. Cancelar\n";

                int escolha = ler_opcao("Escolha o preset: ", 0, static_cast<int>(qtd_presets));
                if (escolha == 0) {
                    continue;
                }

                std::string nome_escolhido = lista[escolha - 1];
                if (ler_sim_nao("Tem certeza que deseja excluir '" + nome_escolhido + "'? (s/n): ")) {
                    if (banco->excluir_preset(id_usuario, nome_escolhido)) {
                        std::cout << "Preset excluido." << std::endl;
                    } else {
                        std::cout << "Nao foi possivel excluir o preset." << std::endl;
                    }
                }
            } catch (const std::exception &e) {
                std::cout << "Erro ao excluir preset: " << e.what() << std::endl;
            }
        }
    }
}

static void exibir_uso(const char *programa) {
    std::cerr << "Uso:\n"
              << "  " << programa << "                           (modo interativo)\n"
              << "  " << programa << " --headless <script.txt>   (processamento em lote)\n"
              << "  " << programa << " <entrada.wav> [saida.wav] (processamento direto)\n";
}

int main(int argc, char *argv[]) {
    // 1. Modo headless via script
    if (argc >= 2 && std::string(argv[1]) == "--headless") {
        if (argc != 3) {
            std::cerr << "Uso: " << argv[0] << " --headless <caminho_script.txt>" << std::endl;
            return 1;
        }
        ModoHeadless headless(argv[2]);
        return headless.executar() ? 0 : 1;
    }

    // 2. Sem argumentos: inicia o modo interativo completo
    if (argc == 1) {
        executar_modo_interativo();
        return 0;
    }

// 3. Ajuda(indica como executar cada modo) ou argumentos inválidos
    std::string primeiro_arg = argv[1];
    if (primeiro_arg == "--help" || primeiro_arg == "-h") {
        exibir_uso(argv[0]);
        return 0;
    }
    if (argc > 3 || (!primeiro_arg.empty() && primeiro_arg[0] == '-')) {
        std::cerr << "Argumentos invalidos.\n";
        exibir_uso(argv[0]);
        return 1;
    }

    // 4. Com argumentos posicionais: mantém o atalho direto [entrada.wav] [saida.wav]
    std::string entrada = argv[1];
    std::string saida = (argc == 3) ? argv[2] : "data/saida/saida.wav";

    try {
        std::cout << "Carregando: " << entrada << std::endl;
        std::unique_ptr<DadosAudio> audio = GerenciadorArquivoWav::carregar(entrada);

        CadeiaFiltros cadeia;
        double p_limpa[] = {80.0, 8000.0};
        double p_realce[] = {2500.0, 6.0};
        double p_vol[] = {1.5};
        cadeia.adicionar_filtro(FabricaFiltros::criar("LimpaRuido", p_limpa, 2));
        cadeia.adicionar_filtro(FabricaFiltros::criar("RealceFrequencia", p_realce, 2));
        cadeia.adicionar_filtro(FabricaFiltros::criar("Volume", p_vol, 1));

        std::cout << "Aplicando " << cadeia.get_quantidade() << " filtros:" << std::endl;
        for (uint32_t i = 0; i < cadeia.get_quantidade(); i++)
            std::cout << "  " << (i + 1) << ". " << cadeia.get_filtro(i)->get_tipo()
                      << " (" << cadeia.get_filtro(i)->get_parametros() << ")" << std::endl;

        cadeia.processar(*audio);

        std::filesystem::path pasta = std::filesystem::path(saida).parent_path();
        if (!pasta.empty())
            std::filesystem::create_directories(pasta);

        GerenciadorArquivoWav::exportar(saida, *audio, true);
        std::cout << "Exportado: " << saida << std::endl;
    } 
    catch (const std::exception &e) {
        std::cerr << "ERRO: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}


