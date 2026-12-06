# Diagramas de classes completos — Na Escuta? (INF112)

**Referência:** declarações de `include/*.hpp`, `include/filtros/*.hpp`, `gui/*.hpp` e `src/filtros/fabrica_filtros.cpp` na branch `main`. Os diagramas refletem a arquitetura implementada no código-fonte, complementados pelo inventário de estruturas auxiliares, namespaces e funções livres ao final de cada seção.

**Convenções UML / Mermaid:**
- **Visibilidade:** `+` público · `-` privado · `#` protegido
- **Modificadores:** `*` método abstrato (itálico) · `$` membro estático (sublinhado)
- **Relacionamentos:** `<|--` herança · `*--` composição/posse · `-->` associação · `..>` dependência/uso

---

## 1. Visão geral da arquitetura (integração entre módulos)

Este diagrama panorâmico mostra como os três modos de execução (**GUI Qt 6**, **Headless** e **Terminal CLI**) compartilham o mesmo núcleo de áudio, filtros e persistência em SQLite3.

```mermaid
classDiagram
  direction TB

  class MainCLI {
    <<main.cpp>>
    +main(argc, argv) int
  }
  class ModoHeadless {
    +executar() bool
  }
  class InterfaceGrafica {
    +carregar()
    +aoProcessar()
    +exportar()
  }

  class GerenciadorArquivoWav {
    +carregar(caminho)$ unique_ptr~DadosAudio~
    +exportar(caminho, dados, sobrescrever)$
  }
  class DadosAudio {
    -CabecalhoWav cabecalho
    -unique_ptr~int16_t~ audio
  }
  class CortadorAudio {
    +cortar(DadosAudio&) const
  }
  class FiltroAudio {
    <<abstract>>
    +processar(DadosAudio&)*
  }
  class CadeiaFiltros {
    +adicionar_filtro(unique_ptr~FiltroAudio~) bool
    +processar(DadosAudio&)
  }
  class FabricaFiltros {
    +criar(tipo, texto)$ unique_ptr~FiltroAudio~
  }
  class GerenciadorBancoDados {
    +salvar_preset(id, nome, cadeia)
    +carregar_preset(id, nome) unique_ptr~CadeiaFiltros~
  }

  MainCLI ..> ModoHeadless : --headless
  MainCLI ..> GerenciadorArquivoWav : modo terminal
  MainCLI ..> CadeiaFiltros : modo terminal

  ModoHeadless *-- DadosAudio
  ModoHeadless *-- CadeiaFiltros
  ModoHeadless *-- GerenciadorBancoDados
  ModoHeadless ..> GerenciadorArquivoWav : usa
  ModoHeadless ..> FabricaFiltros : usa

  InterfaceGrafica *-- DadosAudio
  InterfaceGrafica *-- GerenciadorBancoDados
  InterfaceGrafica ..> GerenciadorArquivoWav : usa
  InterfaceGrafica ..> CortadorAudio : usa
  InterfaceGrafica ..> CadeiaFiltros : monta via ponte
  InterfaceGrafica ..> FabricaFiltros : usa

  FiltroAudio <|-- CadeiaFiltros
  CadeiaFiltros *-- FiltroAudio : 0..64
  FabricaFiltros ..> FiltroAudio : instancia
  GerenciadorBancoDados ..> CadeiaFiltros : serializa / restaura
  GerenciadorBancoDados ..> FabricaFiltros : reconstrói
  GerenciadorArquivoWav ..> DadosAudio : lê / grava
  CortadorAudio ..> DadosAudio : recorta
```

---

## 2. Áudio, WAV e recorte

```mermaid
classDiagram
  direction LR

  class CabecalhoWav {
    -char[4] riffID
    -uint32_t tamanho_arquivo
    -char[4] waveID
    -char[4] fmtID
    -uint32_t fmtSize
    -uint16_t formato_audio
    -uint16_t num_de_canais
    -uint32_t sampleRate
    -uint32_t byteRate
    -uint16_t blockAlign
    -uint16_t bitsPerSample
    -char[4] dataID
    -uint32_t dataSize
    -recalcular_derivados()
    +CabecalhoWav()
    +e_valido() bool
    +e_suportado() bool
    +get_num_de_canais() uint16_t
    +get_sample_rate() uint32_t
    +get_bits_per_sample() uint16_t
    +get_subchunk2_size() uint32_t
    +get_audio_format() uint16_t
    +get_block_align() uint16_t
    +get_byte_rate() uint32_t
    +get_tamanho_arquivo() uint32_t
    +set_num_de_canais(uint16_t)
    +set_sample_rate(uint32_t)
    +set_subchunk2_size(uint32_t)
  }

  class DadosAudio {
    -CabecalhoWav cabecalho
    -unique_ptr~int16_t~ audio
    -uint32_t num_amostras
    +DadosAudio(cabecalho, amostras, quantidade)
    +get_amostras() int16_t*
    +get_audio() int16_t*
    +get_num_amostras() uint32_t
    +substituir_amostras(novas, quantidade)
    +get_cabecalho() CabecalhoWav&
    +get_num_canais() uint16_t
    +get_sample_rate() uint32_t
    +get_bits_per_sample() uint16_t
    +set_num_canais(uint16_t)
    +set_sample_rate(uint32_t)
  }

  class GerenciadorArquivoWav {
    +carregar(caminho)$ unique_ptr~DadosAudio~
    +exportar(caminho, dados, sobrescrever)$
  }

  class CortadorAudio {
    -double inicio_ms
    -double fim_ms
    +ate_o_fim$ double
    +CortadorAudio(inicio_ms, fim_ms)
    +cortar(DadosAudio&) const
    +cortar(DadosAudio&, inicio_ms, fim_ms)$
    +get_inicio_ms() double
    +get_fim_ms() double
  }

  DadosAudio *-- CabecalhoWav : compõe por valor
  GerenciadorArquivoWav ..> DadosAudio : carrega / exporta
  CortadorAudio ..> DadosAudio : modifica amostras
```

### Detalhamento das classes

- **`CabecalhoWav`** (`include/cabecalho_WAV.hpp`): estrutura empacotada (`#pragma pack(1)` com `static_assert` de 44 bytes) que armazena os metadados RIFF/WAVE/PCM. `recalcular_derivados()` mantém `byteRate`, `blockAlign` e `tamanho_arquivo` consistentes após alterações nos setters; `e_valido()` e `e_suportado()` validam marcadores e formato PCM de 16 bits.
- **`DadosAudio`** (`include/dados_audio.hpp`): encapsula `CabecalhoWav` por valor e o buffer de amostras `std::unique_ptr<int16_t[]>`. Cópia desabilitada para evitar duplicação acidental de buffers; `substituir_amostras(...)` permite trocar o vetor de amostras (usado no recorte).
- **`GerenciadorArquivoWav`** (`include/gerenciador_arquivo_WAV.hpp`): fachada com métodos estáticos `carregar` (percorre chunks RIFF até `data`, suportando metadados extras e `WAVE_FORMAT_EXTENSIBLE`) e `exportar` (com proteção contra sobrescrita). Lança exceções da hierarquia `ExcecaoWav`.
- **`CortadorAudio`** (`include/cortador_audio.hpp`): recorta o intervalo `[inicio_ms, fim_ms)` (ou até o fim via `ate_o_fim = -1.0`) e atualiza o tamanho de dados no cabeçalho. Não herda de `FiltroAudio`; é integrado à cadeia por meio de `AdaptadorCortador`.

---

## 3. Hierarquia de filtros, padrões e fábrica

```mermaid
classDiagram
  direction LR

  class FiltroAudio {
    <<abstract>>
    +processar(DadosAudio&)*
    +get_tipo() string*
    +get_parametros() string*
  }

  class CadeiaFiltros {
    -capacidade_max_filtros$ uint32_t
    -unique_ptr~FiltroAudio~ filtros
    -uint32_t capacidade
    -uint32_t quantidade
    -redimensionar()
    +CadeiaFiltros(capacidade_inicial)
    +adicionar_filtro(unique_ptr~FiltroAudio~) bool
    +remover_filtro(indice) bool
    +mover_filtro(atual, destino) bool
    +limpar()
    +get_quantidade() uint32_t
    +get_filtro(indice) FiltroAudio*
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroVolume {
    -double multiplicador
    +FiltroVolume(multiplicador)
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroDistorcao {
    -double drive
    -double limite
    -double reducao_volume_saida
    +FiltroDistorcao(drive, limite, reducao)
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroEco {
    -double atraso_ms
    -double repeticao
    +atraso_max_ms$ double
    +repeticao_max$ double
    +FiltroEco(atraso_ms, repeticao)
    +processar(DadosAudio&)
    +get_atraso_ms() double
    +get_repeticao() double
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroGanhoCanal {
    -double ganho_esquerdo_db
    -double ganho_direito_db
    +ganho_max_db$ double
    +FiltroGanhoCanal(esquerdo, direito)
    +processar(DadosAudio&)
    +get_ganho_esquerdo_db() double
    +get_ganho_direito_db() double
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroNormalizador {
    -double alvo
    -double ganho_max_db
    +alvo_padrao$ double
    +ganho_max_padrao_db$ double
    +ganho_max_limite_db$ double
    +FiltroNormalizador(alvo, ganho_max_db)
    +processar(DadosAudio&)
    +get_alvo() double
    +get_ganho_max_db() double
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroRealceFreq {
    -double frequencia_central
    -double ganho_db
    -double largura_faixa
    +largura_faixa_padrao$ double
    +ganho_max_db$ double
    +FiltroRealceFreq(freq, ganho, largura)
    +processar(DadosAudio&)
    +get_frequencia_central() double
    +get_ganho_db() double
    +get_largura_faixa() double
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroLimpaRuido {
    -double corte_grave
    -double corte_agudo
    -PI$ double
    -Q_BUTTERWORTH$ double
    -passa_alta(fc, fs)$ Biquad
    -passa_baixa(fc, fs)$ Biquad
    -aplicar(Biquad, Estado, x)$ double
    +corte_grave_padrao$ double
    +corte_agudo_padrao$ double
    +FiltroLimpaRuido(grave, agudo)
    +processar(DadosAudio&)
    +get_corte_grave() double
    +get_corte_agudo() double
    +get_tipo() string
    +get_parametros() string
  }

  class FiltroEstereoMono {
    +FiltroEstereoMono()
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }

  class AdaptadorCortador {
    -CortadorAudio cortador
    +AdaptadorCortador(inicio_ms, fim_ms)
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }

  class CortadorAudio {
    -double inicio_ms
    -double fim_ms
    +cortar(DadosAudio&) const
  }

  class FabricaFiltros {
    +max_parametros$ uint32_t
    +criar(tipo, numeros, quantidade)$ unique_ptr~FiltroAudio~
    +criar(tipo, texto)$ unique_ptr~FiltroAudio~
  }

  FiltroAudio <|-- CadeiaFiltros
  FiltroAudio <|-- FiltroVolume
  FiltroAudio <|-- FiltroDistorcao
  FiltroAudio <|-- FiltroEco
  FiltroAudio <|-- FiltroGanhoCanal
  FiltroAudio <|-- FiltroNormalizador
  FiltroAudio <|-- FiltroRealceFreq
  FiltroAudio <|-- FiltroLimpaRuido
  FiltroAudio <|-- FiltroEstereoMono
  FiltroAudio <|-- AdaptadorCortador

  CadeiaFiltros *-- FiltroAudio : possui 0..64 (Composite)
  AdaptadorCortador *-- CortadorAudio : adapta (Adapter)
  FabricaFiltros ..> FiltroAudio : instancia (Factory)
```

### Responsabilidades e padrões de projeto

- **`FiltroAudio`** (`include/filtros/filtro_audio.hpp`): interface abstrata base com destrutor virtual e três métodos virtuais puros (`processar`, `get_tipo`, `get_parametros`).
- **`CadeiaFiltros` — Padrão *Composite*** (`include/filtros/cadeia_filtros.hpp`): herda de `FiltroAudio` e mantém um vetor dinâmico de até 64 `std::unique_ptr<FiltroAudio>`, permitindo aplicar uma sequência inteira de filtros pela mesma interface de um filtro individual.
- **Filtros de efeito e acessibilidade**:
  - `FiltroVolume` (`filtro_volume.hpp`): multiplicador linear de amplitude (padrão `1.0`).
  - `FiltroDistorcao` (`filtro_distorcao.hpp`): *drive*, *clipping* simétrico (`limite`) e atenuação de saída (`reducao_volume_saida`).
  - `FiltroEco` (`filtro_eco.hpp`): atraso com realimentação (`atraso_max_ms = 2000.0`, `repeticao_max = 0.95`), preservando a duração original do arquivo.
  - `FiltroGanhoCanal` (`filtro_ganho_canal.hpp`): ganho independente em dB para canais esquerdo e direito (`±24.0 dB`), atuando em sinais estéreo.
  - `FiltroNormalizador` (`filtro_normalizador_volume.hpp`): normalização de pico até `alvo` (`0.9`) com teto de ganho (`ganho_max_limite_db = 40.0 dB`).
  - `FiltroRealceFreq` (`filtro_realce_freq.hpp`): filtro *peaking* centrado em `frequencia_central` com ganho em dB (`±24.0 dB`) e `largura_faixa`.
  - `FiltroLimpaRuido` (`filtro_limpa_ruido.hpp`): cascata passa-alta (`300 Hz`) e passa-baixa (`3400 Hz`) utilizando estruturas internas privadas `Biquad` e `Estado`.
  - `FiltroEstereoMono` (`filtro_estereo_mono.hpp`): mistura os canais esquerdo e direito pela média e grava o mesmo sinal nos dois canais, mantendo a estrutura de 2 canais do cabeçalho WAV.
- **`AdaptadorCortador` — Padrão *Adapter*** (`src/filtros/fabrica_filtros.cpp`): classe interna à unidade de compilação da fábrica que herda de `FiltroAudio` e encapsula `CortadorAudio`, permitindo usar o recorte temporal dentro da cadeia e de scripts headless.
- **`FabricaFiltros` — Padrão *Factory*** (`include/filtros/fabrica_filtros.hpp`): métodos estáticos sobrecarregados `criar(...)` que validam parâmetros e constroem instâncias polimórficas `std::unique_ptr<FiltroAudio>` a partir de texto ou vetores numéricos.
- **Auxiliares livres**: `int16_t clipping(double)` (`include/filtros/funcoes_auxiliares.hpp`) satura valores para o intervalo PCM16 (`[-32768, 32767]`); `MAX_CANAIS = 8` define o limite de canais suportado pelos buffers de estado dos filtros.

---

## 4. Persistência (SQLite3) e execução headless

```mermaid
classDiagram
  direction LR

  class GerenciadorBancoDados {
    -sqlite3* db
    -nome_max$ uint32_t
    -senha_max$ uint32_t
    -executar(sql)
    -criar_tabelas()
    -existe_id_usuario(id) bool
    -buscar_id_preset(id, nome) int64_t
    +GerenciadorBancoDados(caminho)
    +cadastrar_usuario(nome, senha) int64_t
    +autenticar(nome, senha) int64_t
    +existe_usuario(nome) bool
    +salvar_preset(id, nome, cadeia)
    +carregar_preset(id, nome) unique_ptr~CadeiaFiltros~
    +existe_preset(id, nome) bool
    +listar_presets(id, quantidade) unique_ptr~string~
    +excluir_preset(id, nome) bool
  }

  class Comando {
    -sqlite3* db
    -sqlite3_stmt* stmt
    +Comando(db, sql)
    +texto(posicao, valor)
    +inteiro(posicao, valor)
    +proxima_linha() bool
    +coluna_inteiro(posicao) int64_t
    +coluna_texto(posicao) string
  }

  class ModoHeadless {
    -string caminho_script
    -int sucessos
    -int falhas
    -unique_ptr~DadosAudio~ audio_atual
    -CadeiaFiltros cadeia
    -vector~string~ nomes_filtros
    -unique_ptr~GerenciadorBancoDados~ banco
    -bool usuario_autenticado
    -int64_t id_usuario_atual
    -garantir_banco_aberto(linha) bool
    -interpretar_linha(texto, linha) bool
    -criar_filtro(nome, parametros) unique_ptr~FiltroAudio~
    -exibir_resumo()
    +ModoHeadless(caminho)
    +obter_caminho_banco_padrao()$ path
    +executar() bool
  }

  class GerenciadorArquivoWav {
    +carregar(caminho)$ unique_ptr~DadosAudio~
    +exportar(caminho, dados, sobrescrever)$
  }

  class FabricaFiltros {
    +criar(tipo, numeros, quantidade)$ unique_ptr~FiltroAudio~
  }

  GerenciadorBancoDados *-- Comando : classe interna RAII
  ModoHeadless *-- CadeiaFiltros : compõe por valor
  ModoHeadless *-- GerenciadorBancoDados : possui (unique_ptr)
  ModoHeadless *-- DadosAudio : possui (unique_ptr)
  ModoHeadless ..> GerenciadorArquivoWav : carrega / exporta
  ModoHeadless ..> FabricaFiltros : instancia filtros
  GerenciadorBancoDados ..> CadeiaFiltros : serializa / restaura
  GerenciadorBancoDados ..> FabricaFiltros : reconstrói filtros
```

- **`GerenciadorBancoDados`** (`include/gerenciador_banco_dados.hpp`): gerencia a conexão `sqlite3*` via RAII, cria as tabelas de usuários e presets, valida limites (`nome_max = 50`, `senha_max = 50`) e serializa tipo, parâmetros e ordem dos filtros. Ao carregar um preset, utiliza `FabricaFiltros` para reconstruir a `CadeiaFiltros`.
- **`GerenciadorBancoDados::Comando`**: classe interna privada que encapsula `sqlite3_stmt*` com RAII, garantindo finalização segura das consultas parametrizadas (*prepared statements*).
- **`ModoHeadless`** (`include/modo_headless.hpp`): interpreta scripts `.txt` linha a linha, mantendo o áudio em memória, a cadeia ativa e a sessão autenticada no banco. Erros em comandos individuais são contabilizados em `falhas` sem interromper o restante do lote.

---

## 5. Interface gráfica (Qt 6 Widgets / Multimedia)

```mermaid
classDiagram
  direction TB

  class QMainWindow {
    <<Qt>>
  }
  class QObject {
    <<Qt>>
  }
  class QWidget {
    <<Qt>>
  }

  class InterfaceGrafica {
    -unique_ptr~DadosAudio~ audioCarregado
    -unique_ptr~DadosAudio~ audioResultado
    -unique_ptr~GerenciadorBancoDados~ banco
    -ReprodutorAudio* reprodutor
    -QListWidget* listaCadeia
    -VisualizacaoOnda* ondaOriginal
    -VisualizacaoOnda* ondaProcessada
    -VisualizacaoOnda* ondaCorte
    -bool arquivoCarregado
    -bool ocupado
    -bool audioProcessado
    +InterfaceGrafica(parent)
    +carregar()
    +exportar()
    +aoProcessar()
    +aoAdicionarFiltro()
    +aoEditarFiltro()
    +aoRemoverFiltro()
    +salvarPreset()
    +carregarPreset()
    +excluirPreset()
  }

  class ReprodutorAudio {
    -QByteArray originalPcm
    -QByteArray fontePcm
    -unique_ptr~QBuffer~ fonte
    -unique_ptr~QAudioSink~ saida
    -function callbackEstado
    +definirOriginal(audio)
    +tocarOriginal(erro) bool
    +tocarProcessado(audio, erro) bool
    +pausar()
    +continuar()
    +parar()
    +buscarMs(posicao, erro) bool
  }

  class VisualizacaoOnda {
    -QColor corOnda
    -QVector~Faixa~ faixas
    -double inicioSelecao
    -double fimSelecao
    +definirAudio(audio)
    +habilitarSelecao(bool)
    +definirSelecao(inicio, fim)
    +aoMoverSelecao(callback)
    +limpar()
  }

  class TipoFiltro {
    Volume
    Distorcao
    Eco
    ReforcoFrequencia
    LimpezaFala
    GanhoPorCanal
    NormalizacaoVolume
    EstereoParaMono
  }

  class ParametroDef {
    +QString nome
    +int min
    +int max
    +int padrao
    +QString unidade
  }

  class FiltroDef {
    +QString nome
    +TipoFiltro tipo
    +QVector~ParametroDef~ parametros
  }

  class CadeiaMontada {
    +unique_ptr~CadeiaFiltros~ cadeia
    +QStringList ignorados
    +QString erro
  }

  QMainWindow <|-- InterfaceGrafica
  QObject <|-- ReprodutorAudio
  QWidget <|-- VisualizacaoOnda

  InterfaceGrafica *-- DadosAudio : original / resultado
  InterfaceGrafica *-- GerenciadorBancoDados : conexão exclusiva
  InterfaceGrafica --> ReprodutorAudio : controla transporte
  InterfaceGrafica --> VisualizacaoOnda : 3 visualizações
  InterfaceGrafica ..> GerenciadorArquivoWav : carrega / exporta
  InterfaceGrafica ..> CortadorAudio : recorte manter trecho
  InterfaceGrafica ..> CadeiaMontada : montarCadeia()
  InterfaceGrafica ..> FiltroDef : catálogo GUI
  CadeiaMontada *-- CadeiaFiltros : constrói
  FiltroDef *-- ParametroDef : parâmetros
  FiltroDef --> TipoFiltro : identifica
```

### `InterfaceGrafica` — inventário completo do cabeçalho (`gui/interfacegrafica.hpp`)

Herda publicamente de `QMainWindow` (`Q_OBJECT`). Os ponteiros de interface abaixo são gerenciados pela hierarquia *parent-child* do Qt, enquanto os recursos do domínio (`DadosAudio` e `GerenciadorBancoDados`) utilizam `std::unique_ptr`.

| Grupo funcional | Atributos privados | Responsabilidade |
| --- | --- | --- |
| **Arquivos e estado** | `QLineEdit* campoEntrada`, `QLineEdit* campoSaida`, `QMenu* menuRecentes`, `QString ultimaSaidaAutomatica`, `QLabel* rotuloInfoAudio`, `QLabel* rotuloEstadoAudio`, `QPushButton* botaoExportar` | Seleção de arquivos, histórico recente, metadados e exportação |
| **Configuração de filtro** | `QComboBox* comboFiltros`, `QPushButton* botaoAdicionar`, `QLabel* rotuloParam[2]`, `QSlider* slider[2]`, `QLabel* valorParam[2]` | Seleção no catálogo e ajuste de até dois parâmetros por filtro |
| **Cadeia ativa** | `QListWidget* listaCadeia`, `QPushButton* botaoSubir`, `botaoDescer`, `botaoEditar`, `botaoRemover`, `botaoLimpar` | Reordenação, edição de parâmetros, remoção e limpeza da cadeia |
| **Contas e presets** | `QDialog* dialogoBiblioteca`, `QPushButton* botaoAbrirBiblioteca`, `QLabel* rotuloContaCabecalho`, `QLabel* rotuloAjudaPresets`, `std::unique_ptr<GerenciadorBancoDados> banco`, `int64_t usuarioId`, `QString nomeUsuario`, `QLabel* rotuloConta`, `QComboBox* comboPresets`, `QPushButton* botaoSair`, `botaoSalvarPreset`, `botaoCarregarPreset`, `botaoExcluirPreset` | Autenticação no SQLite3 e gerenciamento de presets por usuário |
| **Recorte e execução** | `QPushButton* botaoProcessar`, `QCheckBox* caixaCorte`, `QCheckBox* corteAteOFim`, `QDoubleSpinBox* inicioCorte`, `QDoubleSpinBox* fimCorte`, `QComboBox* modoCorte`, `VisualizacaoOnda* ondaCorte` | Configuração de recorte temporal e disparo do processamento |
| **Ondas e transporte** | `VisualizacaoOnda* ondaOriginal`, `ondaProcessada`, `QPushButton* botaoOuvirOriginal`, `botaoOuvirProcessado`, `botaoPausarAudio`, `botaoContinuarAudio`, `botaoPararAudio`, `QSlider* sliderProgresso`, `QLabel* rotuloTempo`, `QTimer* timerProgresso`, `ReprodutorAudio* reprodutor` | Renderização das formas de onda e controle de reprodução |
| **Posse de dados e flags** | `std::unique_ptr<DadosAudio> audioCarregado`, `audioResultado`, `bool arquivoCarregado`, `ocupado`, `audioProcessado` | Propriedade exclusiva dos áudios em memória e controle de estados |

- **Eventos protegidos:** `dragEnterEvent(QDragEnterEvent*) override`, `dropEvent(QDropEvent*) override`.
- **Slots privados:** `escolherEntrada()`, `escolherSaida()`, `carregar()`, `exportar()`, `aoMudarFiltro(int)`, `aoAdicionarFiltro()`, `aoEditarFiltro()`, `aoRemoverFiltro()`, `aoLimparCadeia()`, `aoProcessar()`.
- **Métodos auxiliares privados:** `atualizarValor(int)`, `moverFiltro(int)`, `atualizarBotoesCadeia()`, `atualizarEstado()`, `definirOcupado(bool)`, `invalidarAudioAposAlterarCadeia()`, `atualizarMenuRecentes()`, `registrarArquivoRecente(const QString&)`, `atualizarProgressoReproducao()`, `atualizarControlesCorte()`, `sincronizarOndaCorte()`, `iniciarBanco()`, `atualizarPainelPresets()`, `atualizarListaPresets()`, `entrarOuCadastrar()`, `sairDaConta()`, `salvarPreset()`, `carregarPreset()`, `excluirPreset()`.

### Demais classes e módulos auxiliares da GUI

- **`ReprodutorAudio`** (`gui/reprodutor_audio.hpp`): herda de `QObject` (`final`). Gerencia buffers PCM (`QBuffer`) e saída de áudio (`QAudioSink`) do Qt Multimedia para reproduzir, pausar, buscar posição (`buscarMs`) e comparar o áudio original e o processado.
- **`VisualizacaoOnda`** (`gui/visualizacao_onda.hpp`): herda de `QWidget` (`final`). Agrega amostras em faixas visuais (`struct Faixa` com pico e RMS), desenha a forma de onda em `paintEvent` e trata alças de seleção (`enum class Alca`) via eventos de mouse.
- **`catalogo_filtros.hpp` e `ponte_filtros.hpp`**: definem `TipoFiltro`, `ParametroDef`, `FiltroDef` e `CadeiaMontada`, além das funções livres `catalogoFiltros()`, `montarCadeia(...)`, `filtroDisponivel(...)` e `decibelsParaMultiplicador(...)`, fazendo a ponte entre os sliders da GUI e a `FabricaFiltros` do núcleo.
- **Namespaces auxiliares (`gui/preset_conversao_gui.hpp` e `gui/recorte_audio_gui.hpp`)**: `PresetConversaoGui` converte instâncias de `FiltroAudio` carregadas do banco para o formato visual dos controles da GUI (`FiltroVisual`); `RecorteAudioGui::removerIntervalo(...)` remove um trecho intermediário do áudio e atualiza `DadosAudio`.

---

## 6. Hierarquias de exceções

```mermaid
classDiagram
  direction LR

  class runtime_error {
    <<std::runtime_error>>
  }

  class ExcecaoWav {
    +ExcecaoWav(mensagem)
    +~ExcecaoWav() noexcept
  }
  class ArquivoNaoEncontrado {
    +ArquivoNaoEncontrado(caminho)
  }
  class FormatoWavInvalido {
    +FormatoWavInvalido(motivo)
  }
  class CaminhoInvalido {
    +CaminhoInvalido(motivo)
  }
  class ArquivoJaExiste {
    +ArquivoJaExiste(caminho)
  }
  class ErroAcessoArquivo {
    +ErroAcessoArquivo(mensagem)
  }

  class ErroBancoDados {
    +ErroBancoDados(mensagem)
    +~ErroBancoDados() noexcept
  }
  class UsuarioJaExiste {
    +UsuarioJaExiste(nome)
  }
  class LoginInvalido {
    +LoginInvalido()
  }
  class PresetNaoEncontrado {
    +PresetNaoEncontrado(nome)
  }

  runtime_error <|-- ExcecaoWav
  ExcecaoWav <|-- ArquivoNaoEncontrado
  ExcecaoWav <|-- FormatoWavInvalido
  ExcecaoWav <|-- CaminhoInvalido
  ExcecaoWav <|-- ArquivoJaExiste
  ExcecaoWav <|-- ErroAcessoArquivo

  runtime_error <|-- ErroBancoDados
  ErroBancoDados <|-- UsuarioJaExiste
  ErroBancoDados <|-- LoginInvalido
  ErroBancoDados <|-- PresetNaoEncontrado
```

- **Exceções de arquivo WAV** (`include/excecoes_WAV.hpp`): especializam `ExcecaoWav` para distinguir arquivo inexistente, cabeçalho/formato não suportado, caminho inválido, conflito de sobrescrita e erro de leitura/escrita.
- **Exceções de banco de dados** (`include/excecoes_banco.hpp`): especializam `ErroBancoDados` para conflito de cadastro, falha de autenticação e preset inexistente.

---

## 7. Resumo das relações e conceitos de POO aplicados

| Origem → Destino | Relação UML | Papel na arquitetura |
| --- | --- | --- |
| `DadosAudio` → `CabecalhoWav` | Composição por valor (`*--`) | O cabeçalho acompanha o ciclo de vida do objeto de áudio. |
| `DadosAudio` → `int16_t[]` | Composição via `unique_ptr` | Liberação automática de memória (RAII) ao destruir ou substituir amostras. |
| `CadeiaFiltros` → `FiltroAudio` | Composição polimórfica (`*--`) | Padrão *Composite*: gerencia de 0 a 64 filtros concretos pela interface base. |
| Filtros concretos → `FiltroAudio` | Herança pública (`<\|--`) | Polimorfismo dinâmico em `processar(DadosAudio&)`, `get_tipo()` e `get_parametros()`. |
| `AdaptadorCortador` → `CortadorAudio` | Herança + composição | Padrão *Adapter*: integra o recorte temporal à cadeia de filtros sem alterar `CortadorAudio`. |
| `FabricaFiltros` → `FiltroAudio` | Dependência de criação (`..>`) | Padrão *Factory*: centraliza validação e instanciação dos filtros. |
| `GerenciadorBancoDados` → `Comando` | Composição interna (`*--`) | Encapsula `sqlite3_stmt*` com RAII, garantindo finalização segura de consultas SQL. |
| `ModoHeadless` / `InterfaceGrafica` → Núcleo | Posse e dependência | Reutilizam `DadosAudio`, `CadeiaFiltros`, `GerenciadorArquivoWav` e `GerenciadorBancoDados` sem duplicar regras de negócio. |
| `InterfaceGrafica` / `ReprodutorAudio` / `VisualizacaoOnda` → Qt | Herança pública (`<\|--`) | Integração com o ciclo de eventos, pintura e áudio do Qt 6. |
