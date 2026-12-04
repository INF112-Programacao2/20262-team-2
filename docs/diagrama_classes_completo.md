# Diagramas de classes completos — Na Escuta? (INF112)

**Referência:** declarações de `include/*.hpp`, `include/filtros/*.hpp`, `gui/*.hpp` e classe de adaptação em `src/filtros/fabrica_filtros.cpp`, verificadas na `main` pública em **04/12/2026**. Estes desenhos descrevem a **estrutura do código**, não um projeto hipotético. **Não representam todas as funções livres linha a linha**: essas funções, namespaces e estruturas também estão inventariados abaixo.

**Como ler:** `+` público, `-` privado, `#` protegido; `--|>` herança; `*--` composição/posse; `..>` uso/dependência. Em C++, `std::unique_ptr` expressa propriedade exclusiva; ponteiros de controles Qt normalmente participam da hierarquia de objetos Qt (*parent-child*), não representam automaticamente posse exclusiva por `unique_ptr`. Os tipos dos diagramas são simplificados para legibilidade; nas seções seguintes há as assinaturas C++ relevantes.

## 1. Áudio, WAV e recorte — atributos, métodos e relações

```mermaid
classDiagram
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
    -unique_ptr audio
    -uint32_t num_amostras
    +DadosAudio(cabecalho,amostras,quantidade)
    +get_amostras() int16_t*
    +get_audio() int16_t*
    +get_num_amostras() uint32_t
    +substituir_amostras(novas,quantidade)
    +get_cabecalho() CabecalhoWav&
    +get_num_canais() uint16_t
    +get_sample_rate() uint32_t
    +get_bits_per_sample() uint16_t
    +set_num_canais(uint16_t)
    +set_sample_rate(uint32_t)
  }
  class GerenciadorArquivoWav {
    +carregar(caminho)$ unique_ptr
    +exportar(caminho,dados,sobrescrever)$
  }
  class CortadorAudio {
    -double inicio_ms
    -double fim_ms
    +ate_o_fim$ double
    +CortadorAudio(inicio_ms,fim_ms)
    +cortar(DadosAudio&) const
    +cortar(DadosAudio&,inicio_ms,fim_ms)$
    +get_inicio_ms() double
    +get_fim_ms() double
  }
  DadosAudio *-- CabecalhoWav : contem por valor
  GerenciadorArquivoWav ..> DadosAudio : carrega / exporta
  CortadorAudio ..> DadosAudio : modifica amostras
```

### Explicação classe a classe

**`CabecalhoWav` — `include/cabecalho_WAV.hpp`**. Modelo dos metadados WAV PCM: identificadores `riffID`, `waveID`, `fmtID`, `dataID`; tamanhos `tamanho_arquivo`, `fmtSize`, `dataSize`; formato `formato_audio`, `num_de_canais`, `sampleRate`, `byteRate`, `blockAlign`, `bitsPerSample`. Todos **privados**. `recalcular_derivados()` atualiza tamanhos/taxas dependentes; `e_valido()` e `e_suportado()` validam marcadores e formato. Os getters permitem leitura externa, e setters controlados recalculam os campos. Tem `#pragma pack(1)` e `static_assert` exigindo **44 bytes**. **Não herda de nenhuma classe**.

**`DadosAudio` — `include/dados_audio.hpp`**. Contém `CabecalhoWav cabecalho`, `std::unique_ptr<int16_t[]> audio` e `uint32_t num_amostras`, todos privados. Construtor recebe cabeçalho e transfere amostras; bloqueia construtor/atribuição de cópia. Métodos públicos: `get_amostras()` (versões const/não const), `get_audio()`, `get_num_amostras()`, `substituir_amostras(...)`, `get_cabecalho()` (const/não const), getters de canais/taxa/bits e setters de canais/taxa. **Composição** com `CabecalhoWav`; **sem herança**.

**`GerenciadorArquivoWav` — `include/gerenciador_arquivo_WAV.hpp`**. Fachada sem atributos declarados: `static std::unique_ptr<DadosAudio> carregar(const std::string&)` importa WAV, `static void exportar(const std::string&, const DadosAudio&, bool sobrescrever=false)` grava WAV. **Usa `DadosAudio`, não o possui permanentemente**. As falhas usam a hierarquia `ExcecaoWav`.

**`CortadorAudio` — `include/cortador_audio.hpp`**. Estado privado `inicio_ms` e `fim_ms`; constante `ate_o_fim=-1.0`. Construtor configura intervalo, `void cortar(DadosAudio&) const` altera o áudio, sobrecarga estática `cortar(DadosAudio&, double, double)` é atalho, getters leem limites. **Não deriva de `FiltroAudio`**. O filtro compatível com cadeias é o `AdaptadorCortador` descrito a seguir.

## 2. Hierarquia de processamento — TODOS os filtros e a fábrica

```mermaid
classDiagram
  class FiltroAudio {
    <<abstract>>
    +processar(DadosAudio&)*
    +get_tipo() string*
    +get_parametros() string*
  }
  class CadeiaFiltros {
    -capacidade_max_filtros$ uint32_t
    -unique_ptr filtros
    -uint32_t capacidade
    -uint32_t quantidade
    -redimensionar()
    +CadeiaFiltros(capacidade_inicial)
    +adicionar_filtro(unique_ptr) bool
    +remover_filtro(indice) bool
    +mover_filtro(atual,destino) bool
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
    +FiltroDistorcao(drive,limite,reducao)
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }
  class FiltroEco {
    -double atraso_ms
    -double repeticao
    +atraso_max_ms$ double
    +repeticao_max$ double
    +FiltroEco(atraso_ms,repeticao)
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
    +FiltroGanhoCanal(esquerdo,direito)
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
    +FiltroNormalizador(alvo,ganho_max_db)
    +processar(DadosAudio&)
    +get_alvo() double
    +get_ganho_max_db() double
    +get_tipo() string
    +get_parametros() string
  }
  FiltroAudio <|-- CadeiaFiltros
  FiltroAudio <|-- FiltroVolume
  FiltroAudio <|-- FiltroDistorcao
  FiltroAudio <|-- FiltroEco
  FiltroAudio <|-- FiltroGanhoCanal
  FiltroAudio <|-- FiltroNormalizador
  CadeiaFiltros *-- FiltroAudio : contem 0..64
```

```mermaid
classDiagram
  class FiltroAudio {
    <<abstract>>
    +processar(DadosAudio&)*
    +get_tipo() string*
    +get_parametros() string*
  }
  class FiltroRealceFreq {
    -double frequencia_central
    -double ganho_db
    -double largura_faixa
    +largura_faixa_padrao$ double
    +ganho_max_db$ double
    +FiltroRealceFreq(freq,ganho,largura)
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
    -passa_alta(fc,fs)$ Biquad
    -passa_baixa(fc,fs)$ Biquad
    -aplicar(Biquad,Estado,x)$ double
    +corte_grave_padrao$ double
    +corte_agudo_padrao$ double
    +FiltroLimpaRuido(grave,agudo)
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
    +AdaptadorCortador(inicio_ms,fim_ms)
    +processar(DadosAudio&)
    +get_tipo() string
    +get_parametros() string
  }
  class FabricaFiltros {
    +max_parametros$ uint32_t
    +criar(tipo,numeros,quantidade)$ unique_ptr
    +criar(tipo,texto)$ unique_ptr
  }
  FiltroAudio <|-- FiltroRealceFreq
  FiltroAudio <|-- FiltroLimpaRuido
  FiltroAudio <|-- FiltroEstereoMono
  FiltroAudio <|-- AdaptadorCortador
  AdaptadorCortador *-- CortadorAudio : tem por valor
  FabricaFiltros ..> FiltroAudio : retorna unique_ptr
```

### Funções, parâmetros e responsabilidades exatos

- **`FiltroAudio`** (`filtro_audio.hpp`): classe **abstrata** com destrutor virtual e três métodos virtuais puros: `void processar(DadosAudio&)`, `std::string get_tipo() const`, `std::string get_parametros() const`. Sem campos. Todas as classes concretas de filtro e `CadeiaFiltros` **herdam publicamente** dela.
- **`CadeiaFiltros`** (`cadeia_filtros.hpp`): guarda `std::unique_ptr<std::unique_ptr<FiltroAudio>[]> filtros`, capacidade e quantidade (`uint32_t`), limite estático privado `64` e `redimensionar()`. Exposição: construtor `capacidade_inicial=16`, `adicionar_filtro`, `remover_filtro`, `mover_filtro`, `limpar`, `get_quantidade`, `get_filtro` (ponteiro **não proprietário**), além das três sobrescritas de `FiltroAudio`. É uma **composição recursiva permitida por polimorfismo**: a cadeia também é um filtro e contém objetos do tipo base.
- **`FiltroVolume`** (`filtro_volume.hpp`): campo privado `multiplicador`, construtor com padrão `1.0`, processamento in-place e os métodos de descrição `get_tipo/get_parametros`.
- **`FiltroDistorcao`** (`filtro_distorcao.hpp`): campos privados `drive`, `limite`, `reducao_volume_saida`; construtor recebe os três, `processar` aplica o efeito, getters textuais serializam tipo/parâmetros.
- **`FiltroEco`** (`filtro_eco.hpp`): campos privados `atraso_ms`, `repeticao`; constantes públicas `atraso_max_ms=2000.0` e `repeticao_max=0.95`. Possui construtor, `processar`, getters dos dois parâmetros e descritores textuais. A duração do arquivo não é estendida para conter a cauda.
- **`FiltroGanhoCanal`** (`filtro_ganho_canal.hpp`): campos privados `ganho_esquerdo_db` e `ganho_direito_db`; limite público `ganho_max_db=24.0`. Possui construtor, `processar`, getters numéricos e descritores textuais. Projetado para áudio estéreo.
- **`FiltroNormalizador`** (`filtro_normalizador_volume.hpp`): campos privados `alvo`, `ganho_max_db`; constantes públicas `alvo_padrao=0.9`, `ganho_max_padrao_db=30.0`, `ganho_max_limite_db=40.0`; construtor com padrões, `processar`, getters e descritores textuais.
- **`FiltroRealceFreq`** (`filtro_realce_freq.hpp`): `frequencia_central`, `ganho_db`, `largura_faixa` privados; constantes públicas `largura_faixa_padrao=1.0` e `ganho_max_db=24.0`; construtor, `processar`, três getters numéricos e descritores.
- **`FiltroLimpaRuido`** (`filtro_limpa_ruido.hpp`): `corte_grave`, `corte_agudo` privados; constantes privadas `PI`, `Q_BUTTERWORTH`; constantes públicas de corte padrão (`300.0`, `3400.0`). Estruturas internas privadas: `Biquad { b0,b1,b2,a1,a2 }` e `Estado { x1,x2,y1,y2 }`. Auxiliares privados estáticos: `passa_alta(fc,fs)`, `passa_baixa(fc,fs)`, `aplicar(f,estado,amostra)`. Construtor, `processar`, getters e descritores textuais.
- **`FiltroEstereoMono`** (`filtro_estereo_mono.hpp`): sem atributos próprios; construtor padrão, `processar` e descritores textuais. Mistura L/R mas **continua com dois canais** na implementação, diferentemente de uma conversão estrutural para mono 1 canal.
- **`AdaptadorCortador`** (`src/filtros/fabrica_filtros.cpp`): classe **interna à unidade de implementação**, herda de `FiltroAudio`, **contém um `CortadorAudio cortador` privado**. Construtor recebe início/fim, `processar` delega a `cortador.cortar(audio)`, `get_tipo` retorna `Cortador`, `get_parametros` serializa intervalo (incluindo `fim`). Não há um cabeçalho público `filtro_cortador.hpp` nessa árvore.
- **`FabricaFiltros`** (`fabrica_filtros.hpp`): não herda de `FiltroAudio` e não guarda estado. Constante `max_parametros=4`; duas funções **estáticas** `criar(const std::string&, const double*, uint32_t)` e `criar(const std::string&, const std::string&)`, ambas retornando `std::unique_ptr<FiltroAudio>`. A implementação faz validação, interpretação dos parâmetros e construção dos tipos concretos.

**Função livre auxiliar:** `int16_t clipping(double valor)` (`funcoes_auxiliares.hpp`) limita a amostra aos valores PCM16; `MAX_CANAIS=8` é constante do cabeçalho de filtros, **não é atributo de uma classe**.

## 3. SQLite e execução headless — relações e composição

```mermaid
classDiagram
  class GerenciadorBancoDados {
    -sqlite3* db
    -nome_max$ uint32_t
    -senha_max$ uint32_t
    -executar(sql)
    -criar_tabelas()
    -existe_id_usuario(id) bool
    -buscar_id_preset(id,nome) int64_t
    +GerenciadorBancoDados(caminho)
    +cadastrar_usuario(nome,senha) int64_t
    +autenticar(nome,senha) int64_t
    +existe_usuario(nome) bool
    +salvar_preset(id,nome,cadeia)
    +carregar_preset(id,nome) unique_ptr
    +existe_preset(id,nome) bool
    +listar_presets(id,quantidade) unique_ptr
    +excluir_preset(id,nome) bool
  }
  class Comando {
    -sqlite3* db
    -sqlite3_stmt* stmt
    +Comando(db,sql)
    +texto(posicao,valor)
    +inteiro(posicao,valor)
    +proxima_linha() bool
    +coluna_inteiro(posicao) int64_t
    +coluna_texto(posicao) string
  }
  class ModoHeadless {
    -string caminho_script
    -int sucessos
    -int falhas
    -unique_ptr audio_atual
    -CadeiaFiltros cadeia
    -vector nomes_filtros
    -unique_ptr banco
    -bool usuario_autenticado
    -int64_t id_usuario_atual
    -garantir_banco_aberto(linha) bool
    -interpretar_linha(texto,linha) bool
    -criar_filtro(nome,parametros) unique_ptr
    -exibir_resumo()
    +ModoHeadless(caminho)
    +obter_caminho_banco_padrao()$ path
    +executar() bool
  }
  GerenciadorBancoDados *-- Comando : classe interna RAII
  ModoHeadless *-- CadeiaFiltros : campo por valor
  ModoHeadless *-- GerenciadorBancoDados : unique_ptr
  ModoHeadless *-- DadosAudio : unique_ptr
  GerenciadorBancoDados ..> CadeiaFiltros : serializa e recria
  GerenciadorBancoDados ..> FabricaFiltros : reconstroi filtros
```

**`GerenciadorBancoDados` — `include/gerenciador_banco_dados.hpp`**. Possui `sqlite3* db` e constantes privadas `nome_max=50`, `senha_max=50`. Operações internas `executar(const char*)`, `criar_tabelas()`, `existe_id_usuario(int64_t)`, `buscar_id_preset(int64_t,const std::string&)`. O construtor abre/cria banco; destrutor fecha conexão; **cópia e movimento desabilitados**. API pública: `cadastrar_usuario`, `autenticar`, `existe_usuario`, `salvar_preset`, `carregar_preset`, `existe_preset`, `listar_presets`, `excluir_preset`. O banco guarda o tipo, parâmetros e ordem para reconstrução da `CadeiaFiltros` com a fábrica. **Senhas em texto simples**: somente demonstração com dados fictícios.

**`GerenciadorBancoDados::Comando` — classe interna privada**. Campos `sqlite3* db`, `sqlite3_stmt* stmt`. Construtor prepara SQL, destrutor libera `stmt` por RAII; cópia proibida. `texto`, `inteiro` vinculam parâmetros; `proxima_linha` executa/avança; `coluna_inteiro`, `coluna_texto` extraem dados. A estrutura interna evita acesso direto de outras classes aos detalhes do SQL preparado.

**`ModoHeadless` — `include/modo_headless.hpp`**. **Não herda de nenhuma classe.** Campos: nome de script, contadores de sucesso/falha, `std::unique_ptr<DadosAudio> audio_atual`, `CadeiaFiltros cadeia` por valor, `std::vector<std::string> nomes_filtros`, `std::unique_ptr<GerenciadorBancoDados> banco`, estado de autenticação e ID do usuário. Públicos: construtor, `static std::filesystem::path obter_caminho_banco_padrao()`, `bool executar()`. Privados: `garantir_banco_aberto(int)`, `interpretar_linha(const std::string&,int)`, `criar_filtro(const std::string&, const std::vector<double>&)`, `exibir_resumo()`. O interpretador usa o núcleo; uma falha em determinado comando entra na contagem de falhas, não equivale automaticamente a uma interrupção imediata do script inteiro.

## 4. GUI Qt — classes, classes de dados e auxiliares

```mermaid
classDiagram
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
    -unique_ptr audioCarregado
    -unique_ptr audioResultado
    -unique_ptr banco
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
    -unique_ptr fonte
    -unique_ptr saida
    -callbackEstado
    +definirOriginal(audio)
    +tocarOriginal(erro) bool
    +tocarProcessado(audio,erro) bool
    +pausar()
    +continuar()
    +parar()
    +buscarMs(posicao,erro) bool
  }
  class VisualizacaoOnda {
    -QColor corOnda
    -QVector faixas
    -double inicioSelecao
    -double fimSelecao
    +definirAudio(audio)
    +habilitarSelecao(bool)
    +definirSelecao(inicio,fim)
    +aoMoverSelecao(callback)
    +limpar()
  }
  class CadeiaMontada {
    +unique_ptr cadeia
    +QStringList ignorados
    +QString erro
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
    +QVector parametros
  }
  QMainWindow <|-- InterfaceGrafica
  QObject <|-- ReprodutorAudio
  QWidget <|-- VisualizacaoOnda
  InterfaceGrafica *-- DadosAudio : original / resultado
  InterfaceGrafica *-- GerenciadorBancoDados : conexao
  InterfaceGrafica --> ReprodutorAudio : controla
  InterfaceGrafica --> VisualizacaoOnda : 3 visoes
  InterfaceGrafica ..> CadeiaMontada : montarCadeia()
  FiltroDef *-- ParametroDef : descricao visual
```

### `InterfaceGrafica` — inventário completo do cabeçalho

Fonte: `gui/interfacegrafica.hpp`. **Herda publicamente de `QMainWindow`**, usa `Q_OBJECT`, construtor `explicit InterfaceGrafica(QWidget* parent=nullptr)` e destrutor com `override`. A lista abaixo reproduz os membros declarados; os widgets são ponteiros Qt. Nenhum desses campos implementa, por si só, filtros DSP.

| Grupo | Atributos privados (tipo e nome) | Papel |
|---|---|---|
| Arquivos/estado | `QLineEdit* campoEntrada`, `QLineEdit* campoSaida`, `QMenu* menuRecentes`, `QString ultimaSaidaAutomatica`, `QLabel* rotuloInfoAudio`, `QLabel* rotuloEstadoAudio`, `QPushButton* botaoExportar` | Entrada, destino, recentes, estado e exportação |
| Seleção do filtro | `QComboBox* comboFiltros`, `QPushButton* botaoAdicionar`, `QLabel* rotuloParam[2]`, `QSlider* slider[2]`, `QLabel* valorParam[2]` | Catálogo e até dois controles por filtro |
| Organização da cadeia | `QListWidget* listaCadeia`, `QPushButton* botaoSubir`, `botaoDescer`, `botaoEditar`, `botaoRemover`, `botaoLimpar` | Ordenação, edição, remoção e limpeza |
| Autenticação/presets | `QDialog* dialogoBiblioteca`, `QPushButton* botaoAbrirBiblioteca`, `QLabel* rotuloContaCabecalho`, `QLabel* rotuloAjudaPresets`, `std::unique_ptr<GerenciadorBancoDados> banco`, `int64_t usuarioId`, `QString nomeUsuario`, `QLabel* rotuloConta`, `QComboBox* comboPresets`, `QPushButton* botaoSair`, `botaoSalvarPreset`, `botaoCarregarPreset`, `botaoExcluirPreset` | Conexão exclusiva, sessão e biblioteca de presets |
| Recorte | `QPushButton* botaoProcessar`, `QCheckBox* caixaCorte`, `QCheckBox* corteAteOFim`, `QDoubleSpinBox* inicioCorte`, `QDoubleSpinBox* fimCorte`, `QComboBox* modoCorte`, `VisualizacaoOnda* ondaCorte` | Seleção de trechos e processamento |
| Ondas/reprodução | `VisualizacaoOnda* ondaOriginal`, `ondaProcessada`, `QPushButton* botaoOuvirOriginal`, `botaoOuvirProcessado`, `botaoPausarAudio`, `botaoContinuarAudio`, `botaoPararAudio`, `QSlider* sliderProgresso`, `QLabel* rotuloTempo`, `QTimer* timerProgresso`, `ReprodutorAudio* reprodutor` | Apresentação e transporte do áudio |
| Memória e estado | `std::unique_ptr<DadosAudio> audioCarregado`, `audioResultado`, `bool arquivoCarregado`, `ocupado`, `audioProcessado` | Posse exclusiva de WAVs e validade dos resultados |

**Métodos protegidos (eventos Qt):** `dragEnterEvent(QDragEnterEvent*) override`, `dropEvent(QDropEvent*) override`.

**Slots privados (ações disparadas pela interface):** `escolherEntrada()`, `escolherSaida()`, `carregar()`, `exportar()`, `aoMudarFiltro(int)`, `aoAdicionarFiltro()`, `aoEditarFiltro()`, `aoRemoverFiltro()`, `aoLimparCadeia()`, `aoProcessar()`.

**Demais métodos privados:** `atualizarValor(int)`, `moverFiltro(int)`, `atualizarBotoesCadeia()`, `atualizarEstado()`, `definirOcupado(bool)`, `invalidarAudioAposAlterarCadeia()`, `atualizarMenuRecentes()`, `registrarArquivoRecente(const QString&)`, `atualizarProgressoReproducao()`, `atualizarControlesCorte()`, `sincronizarOndaCorte()`, `iniciarBanco()`, `atualizarPainelPresets()`, `atualizarListaPresets()`, `entrarOuCadastrar()`, `sairDaConta()`, `salvarPreset()`, `carregarPreset()`, `excluirPreset()`.

### `ReprodutorAudio` — atributos e métodos

Fonte: `gui/reprodutor_audio.hpp`. **Herda de `QObject`**, `final`. Privados: `QByteArray originalPcm`, `fontePcm`; `int taxaOriginal`, `canaisOriginais`, `taxaAtual`, `canaisAtuais`; `qint64 inicioAtualMs`; `std::unique_ptr<QBuffer> fonte`, `std::unique_ptr<QAudioSink> saida`; `std::function<void()> callbackEstado`. Privados: `iniciar(const QByteArray&,int,int,QString&,qint64=0)`, `notificar()`. Públicos: construtor/destrutor, `definirOriginal`, `limpar`, `parar`, `temOriginal`, `tocando`, `pausado`, `reproduzindo`, `pausar`, `continuar`, `tocarOriginal`, `tocarProcessado`, `duracaoMs`, `posicaoMs`, `buscarMs`, `aoAlterarEstado`. Qt Multimedia é **opcional para a compilação da GUI**, mas obrigatório para reproduzir som.

### `VisualizacaoOnda` — atributos e métodos

Fonte: `gui/visualizacao_onda.hpp`. **Herda de `QWidget`**, `final`. Privados: `QColor corOnda`, `QVector<Faixa> faixas`, `bool selecaoHabilitada`, `double inicioSelecao`, `fimSelecao`, `Alca arrastando`, `std::function<void(double,double)> quandoMoverSelecao`. Tipos internos privados: `enum class Alca { Nenhuma, Inicio, Fim }` e `struct Faixa { float pico; double somaQuadrados; uint32_t contagem; float nivel; }`. Métodos privados `posicaoPixel` e `moverAlca`; eventos protegidos `paintEvent`, `mousePressEvent`, `mouseMoveEvent`, `mouseReleaseEvent`. API pública: construtor, `limpar`, `habilitarSelecao`, `definirSelecao`, `aoMoverSelecao`, `definirAudio`. **A visualização resume amostras e não altera WAVs**.

### Estruturas e funções que NÃO são classes de domínio

- **`TipoFiltro`** (`gui/catalogo_filtros.hpp`): `enum class` com `Volume`, `Distorcao`, `Eco`, `ReforcoFrequencia`, `LimpezaFala`, `GanhoPorCanal`, `NormalizacaoVolume`, `EstereoParaMono`.
- **`ParametroDef`**: campos públicos `QString nome`, `int min`, `max`, `padrao`, `QString unidade`.
- **`FiltroDef`**: `QString nome`, `TipoFiltro tipo`, `QVector<ParametroDef> parametros`. A função **livre** `catalogoFiltros()` devolve o catálogo imutável.
- **`CadeiaMontada`** (`gui/ponte_filtros.hpp`): `std::unique_ptr<CadeiaFiltros> cadeia`, `QStringList ignorados`, `QString erro`; resultado de `montarCadeia(const QList<QVariantList>&)`. Outras funções livres: `filtroDisponivel(TipoFiltro)`, `decibelsParaMultiplicador(int)`; limite `LIMITE_FILTROS_CADEIA=64`.
- **`PresetConversaoGui::FiltroVisual`** (`gui/preset_conversao_gui.hpp`): `std::string tipo`, `std::vector<int> parametros`; **namespace**, não classe de serviço. Funções livres `lerParametros`, `exigir`, `inteiroExato`, `converter(const FiltroAudio&)`. Converte parâmetros persistidos ao subconjunto de controles representáveis na GUI.
- **`RecorteAudioGui`** (`gui/recorte_audio_gui.hpp`): **namespace**, não classe; função `removerIntervalo(DadosAudio&,double,double)` elimina trecho e chama `substituir_amostras`.

## 5. Hierarquias de exceções — métodos e heranças

```mermaid
classDiagram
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

Os construtores recebem o contexto necessário à mensagem de erro e os destrutores são sobrescritos. As classes derivadas não declaram atributos próprios no cabeçalho. **Exceções WAV** (`include/excecoes_WAV.hpp`): arquivo ausente, formato inválido, destino inválido, arquivo existente e falha de acesso. **Exceções SQLite** (`include/excecoes_banco.hpp`): nome duplicado, login recusado e preset inexistente. Ambas herdam de `std::runtime_error`, permitindo `catch` de base ou especializado.

## 6. Relações, dependências, POO e observações para apresentação

| Origem → Destino | Relação real | Justificativa no código |
|---|---|---|
| `DadosAudio` → `CabecalhoWav` | **Composição por valor** | O cabeçalho é membro do áudio e tem o mesmo ciclo de vida. |
| `DadosAudio` → amostras `int16_t[]` | **Composição por `unique_ptr`** | A memória é liberada automaticamente quando substituída/destruída. |
| `CadeiaFiltros` → `FiltroAudio` | **Composição polimórfica** | Cada filtro pertence à cadeia por `unique_ptr`; pode conter subclasses. |
| Filtros concretos → `FiltroAudio` | **Herança pública** | Substituem interface virtual `processar`, `get_tipo`, `get_parametros`. |
| `AdaptadorCortador` → `FiltroAudio` | **Herança e composição** | Encaixa o `CortadorAudio` na cadeia sem mudar a classe de recorte. |
| `GerenciadorArquivoWav` → `DadosAudio` | **Dependência** | Cria/repassa dados WAV, sem manter atributo de áudio. |
| `GerenciadorBancoDados` → `CadeiaFiltros`/`FabricaFiltros` | **Dependência** | Persiste texto/ordem e recria objetos ao carregar preset. |
| `ModoHeadless` → `DadosAudio`, `CadeiaFiltros`, banco | **Posse/associação** | Mantém áudio, cadeia ativa e conexão durante execução do script. |
| `InterfaceGrafica` → `QMainWindow` | **Herança Qt** | Recebe eventos e controla widgets. |
| `ReprodutorAudio` → `QObject` | **Herança Qt** | Gerencia callback e ciclo de reprodução. |
| `VisualizacaoOnda` → `QWidget` | **Herança Qt** | Desenha onda e trata mouse. |
| `InterfaceGrafica` → núcleo | **Dependência e propriedade explícita** | Mantém `unique_ptr` de áudios e banco, monta cadeia via ponte. |

**POO demonstrada:** abstração (`FiltroAudio`), herança (filtros/Qt/exceções), polimorfismo (`processar` virtual), encapsulamento (campos privados com getters), composição (áudio, cadeia, conexão), RAII e smart pointers (`unique_ptr`), TADs (`DadosAudio`/`CabecalhoWav`), exceções específicas e modularização entre `.hpp` e `.cpp`.

**O que não deve ser afirmado sem teste:** funcionamento em qualquer computador, aprovação automática dos 44 casos de GUI, hashes de senha, conversão estrutural de estéreo para um canal, ou que o `CortadorAudio` herda diretamente de `FiltroAudio`.

**Rastreabilidade:** [README principal](../README.md), [contrato da interface](interface-gui.md), código em [`include/`](https://github.com/INF112-Programacao2/20262-team-2/tree/main/include) e [`gui/`](https://github.com/INF112-Programacao2/20262-team-2/tree/main/gui).
