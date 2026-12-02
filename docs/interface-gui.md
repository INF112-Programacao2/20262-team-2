# Interface gráfica — implementação atual e contrato com o núcleo

> **Projeto:** Na Escuta? — INF112 / Programação II (C++17, Qt 6 Widgets).
> **Estado de referência:** integração da `interface-qt` à `main` pelo Pull Request #1 (02/12/2026).
> **Escopo deste documento:** explicar as classes, os contratos e os fluxos **implementados** na GUI. Instruções de instalação e compilação: [`gui/README.md`](../gui/README.md). Instruções gerais: [`README.md`](../README.md).

## 1. Situação e limites

A interface em `gui/` **está integrada ao núcleo** de leitura/escrita WAV, ao processamento por filtros, ao recorte, à reprodução e ao gerenciador SQLite. Não se trata mais de uma GUI isolada com pontos `TODO` de integração.

Na validação em Windows, a equipe compilou a GUI e confirmou abertura, autenticação, salvamento e recuperação de presets após reiniciar. Esses testes **não substituem** compilação do zero a partir de um ZIP em outro computador, nem testes de Linux e de todos os cenários excepcionais.

A GUI e o executável de console são entradas diferentes do projeto: `gui/main.cpp` inicia `QApplication`; `main.cpp` na raiz executa o programa de terminal. A documentação da GUI **não atesta** a existência de um interpretador de scripts headless: esse requisito deve ser conferido no executável de terminal separadamente.

## 2. Componentes e responsabilidades

| Componente | Arquivo principal | Responsabilidade |
| --- | --- | --- |
| `InterfaceGrafica` | `gui/interfacegrafica.hpp/.cpp` | Janela Qt, eventos, entrada/saída, lista de filtros, estados, recorte e ações de conta/presets. |
| Catálogo da GUI | `gui/catalogo_filtros.hpp` | Nomes, limites, unidades e valores padrão dos controles; **não** implementa DSP. |
| Ponte de filtros | `gui/ponte_filtros.hpp/.cpp` | Traduz os valores inteiros da interface em objetos concretos do núcleo e cria a cadeia na ordem visual. |
| `ReprodutorAudio` | `gui/reprodutor_audio.hpp/.cpp` | Reprodução original/processada, pausa e parada, com Qt Multimedia quando disponível. |
| `VisualizacaoOnda` | `gui/visualizacao_onda.hpp` | Apresenta a amplitude do áudio; também auxilia a seleção de recorte. |
| `RecorteAudioGui` | `gui/recorte_audio_gui.hpp` | Implementa a remoção do intervalo selecionado, sem modificar o núcleo. |
| `PresetConversaoGui` | `gui/preset_conversao_gui.hpp` | Converte filtros persistidos nos controles da tela, validando parâmetros representáveis. |
| `GerenciadorArquivoWav` | `include/gerenciador_arquivo_WAV.hpp` | Lê e exporta arquivos WAV; a implementação fica em `src/`. |
| `DadosAudio` e `CabecalhoWav` | `include/dados_audio.hpp`, `include/cabecalho_WAV.hpp` | Armazenam amostras e metadados do WAV. |
| `FiltroAudio` e `CadeiaFiltros` | `include/filtros/` | Interface abstrata dos filtros e execução sequencial com propriedade dos objetos. |
| `CortadorAudio` | `include/cortador_audio.hpp` | Mantém um intervalo de áudio; não é derivado de `FiltroAudio`. |
| `GerenciadorBancoDados` e `FabricaFiltros` | `include/gerenciador_banco_dados.hpp`, `include/filtros/fabrica_filtros.hpp` | Autenticação, presets SQLite e reconstrução de filtros persistidos. |

### Fluxo de processamento

1. `InterfaceGrafica::carregar()` valida a seleção e chama `GerenciadorArquivoWav::carregar(...)`. O resultado fica em `audioCarregado` (`std::unique_ptr<DadosAudio>`).
2. A lista visual armazena identificadores e até dois parâmetros inteiros por filtro (`QVariantList`). `montarCadeia(...)`, em `ponte_filtros.cpp`, cria os filtros reais e os transfere para `CadeiaFiltros` com `std::move`.
3. `InterfaceGrafica::aoProcessar()` **recarrega** o WAV de entrada para produzir um resultado independente do original; aplica o recorte selecionado e depois a cadeia. O novo áudio fica em `audioResultado`.
4. `InterfaceGrafica::exportar()` confirma sobrescrita quando necessário e chama a rotina do núcleo para gravar o resultado.
5. Alterações no arquivo ou na configuração invalidam o resultado processado anterior, evitando exportar áudio que já não corresponda à seleção atual.

## 3. Contratos públicos — assinaturas reais

Os exemplos abaixo refletem os cabeçalhos do núcleo presentes na integração analisada. A implementação e a evolução dessas APIs pertencem aos responsáveis pelos respectivos arquivos.

### 3.1 Leitura e exportação WAV

Arquivo: `include/gerenciador_arquivo_WAV.hpp`.

```cpp
static std::unique_ptr<DadosAudio> carregar(const std::string &caminho);
static void exportar(const std::string &caminho,
                     const DadosAudio &dados,
                     bool sobrescrever = false);
```

`carregar` **não retorna ponteiro cru**: devolve a propriedade de `DadosAudio` por `std::unique_ptr`. `exportar` recebe o áudio por referência constante; a permissão de sobrescrita é explícita. O núcleo lança exceções quando há falhas. A GUI realiza validações prévias e mostra os erros em `QMessageBox`.

**Atenção a caminhos Windows:** a interface usa conversões de `QString` para `std::string`; testes com caminhos contendo acentos e outros caracteres Unicode ainda devem ser realizados antes de declarar suporte universal.

### 3.2 Amostras e metadados

Arquivo: `include/dados_audio.hpp`.

```cpp
DadosAudio(const CabecalhoWav &cabecalho,
           std::unique_ptr<int16_t[]> audio,
           uint32_t num_amostras);
int16_t *get_amostras();
uint32_t get_num_amostras() const;
CabecalhoWav &get_cabecalho();
void substituir_amostras(std::unique_ptr<int16_t[]> novas,
                         uint32_t quantidade);
```

A classe guarda o vetor com `std::unique_ptr<int16_t[]>`, e **a cópia do objeto é desabilitada**, evitando dupla liberação. Em estéreo, as amostras são intercaladas entre canais. Alguns filtros modificam as amostras *in-place*; por isso, a GUI processa uma nova leitura do arquivo e preserva o áudio original carregado para exibição/comparação.

### 3.3 Abstração e propriedade da cadeia de filtros

Arquivos: `include/filtros/filtro_audio.hpp` e `include/filtros/cadeia_filtros.hpp`.

```cpp
// Em FiltroAudio (classe abstrata):
virtual void processar(DadosAudio &audio) = 0;
virtual std::string get_tipo() const = 0;
virtual std::string get_parametros() const = 0;

// Em CadeiaFiltros:
explicit CadeiaFiltros(uint32_t capacidade_inicial = 16);
bool adicionar_filtro(std::unique_ptr<FiltroAudio> filtro);
bool remover_filtro(uint32_t indice);
bool mover_filtro(uint32_t origem, uint32_t destino);
void limpar();
uint32_t get_quantidade() const;
FiltroAudio *get_filtro(uint32_t indice) const;
void processar(DadosAudio &audio) override;
```

`CadeiaFiltros` **é dona dos filtros**: cada objeto é armazenado em `std::unique_ptr<FiltroAudio>`. A criação na GUI usa `std::make_unique` e a transferência de propriedade usa `std::move`. `get_filtro` fornece apenas acesso ao filtro existente; o chamador **não deve liberar** esse ponteiro. O limite de segurança do núcleo é de **64 filtros**.

## 4. Filtros disponíveis e conversões da interface

| Controle da GUI | Classe real | Parâmetros usados na ponte |
| --- | --- | --- |
| Ganho de volume | `FiltroVolume` | dB convertido em multiplicador `10^(dB/20)` |
| Distorção | `FiltroDistorcao` | Intensidade → `drive`, limite percentual e redução de saída fixa em `0,8` na GUI |
| Eco / Delay | `FiltroEco` | Atraso em milissegundos e repetição percentual convertida em fração |
| Ganho por canal | `FiltroGanhoCanal` | Ganho esquerdo e direito em dB; exige estéreo |
| Reforço de frequência | `FiltroRealceFreq` | Frequência central e ganho em dB; largura usa o padrão do construtor |
| Limpeza de fala | `FiltroLimpaRuido` | Corte grave e corte agudo em Hz |
| Normalização de volume | `FiltroNormalizador` | Pico-alvo (%) convertido em fração e ganho máximo em dB |
| Estéreo para mono | `FiltroEstereoMono` | Sem sliders; mescla os canais, mantendo a estrutura de dois canais com o mesmo sinal |

Os oito filtros têm implementações no núcleo e constam em `gui/ponte_filtros.cpp`. A GUI oferece **no máximo dois controles inteiros por filtro**, mesmo quando um construtor do núcleo aceita parâmetros adicionais.

### Recorte (fora da cadeia)

`CortadorAudio` mantém o intervalo selecionado. `RecorteAudioGui::removerIntervalo` remove o intervalo selecionado e une o restante. Ambas as ações ocorrem **antes** dos filtros quando o recorte está habilitado; o recorte sozinho também pode ser processado. A seleção visual utiliza duas alças na forma de onda, sincronizadas com os controles de tempo.

## 5. Contas e presets (SQLite)

A conexão pertence a `GerenciadorBancoDados`, instanciado pela interface com `std::unique_ptr`. O banco `na_escuta.sqlite3` fica no diretório de dados do usuário retornado por `QStandardPaths::AppDataLocation`, **não** na pasta de build ou no repositório.

```cpp
int64_t cadastrar_usuario(const std::string &nome,
                          const std::string &senha);
int64_t autenticar(const std::string &nome,
                   const std::string &senha);
void salvar_preset(int64_t id_usuario,
                   const std::string &nome,
                   const CadeiaFiltros &cadeia);
std::unique_ptr<CadeiaFiltros> carregar_preset(int64_t id_usuario,
                                              const std::string &nome);
std::unique_ptr<std::string[]> listar_presets(int64_t id_usuario,
                                              uint32_t &quantidade);
bool excluir_preset(int64_t id_usuario, const std::string &nome);
```

- **Antes de entrar:** o cabeçalho apresenta **Entrar / Cadastrar**.
- **Depois da autenticação:** ficam disponíveis **Meus presets** e **Sair**; o gerenciador de presets abre após o login/cadastro bem-sucedido.
- **Salvar:** a GUI monta a cadeia real e chama `salvar_preset`; o banco persiste tipo, parâmetros e ordem dos filtros.
- **Carregar:** `carregar_preset` reconstrói a cadeia usando `FabricaFiltros`; `PresetConversaoGui` verifica se cada parâmetro pode ser representado nos controles da interface. Valores decimais ou configurações não suportadas são recusados com aviso, sem substituir a cadeia atual.
- **Excluir:** usa `excluir_preset`, com confirmação. O recorte de áudio **não faz parte** dos presets.

**Limites conhecidos:** o núcleo armazena senhas em texto simples nesta versão acadêmica; usar somente credenciais fictícias. A exclusão de presets e a integridade referencial do SQLite merecem testes adicionais do núcleo. O comportamento do banco em outras contas, arquivos corrompidos e falhas de gravação ainda exige validação sistemática.

## 6. Tratamento de erros, memória e dependências

- `InterfaceGrafica` trata erros previsíveis de entrada/saída, pede confirmação de sobrescrita e captura `std::exception`, exibindo a mensagem ao usuário. O núcleo continua responsável pela validação interna dos dados WAV e pelas exceções específicas.
- A memória dos áudios, da cadeia e da conexão do banco é gerida principalmente por `std::unique_ptr`; a propriedade não é compartilhada por ponteiros crus retornados por getters.
- Qt6 **Widgets** é obrigatório. Qt6 **Multimedia** é opcional: sem ele, o CMake pode compilar a GUI, mas a reprodução fica indisponível.
- SQLite3 de desenvolvimento é obrigatório na compilação atual da GUI. No Windows, as DLLs do Qt e do SQLite devem estar acessíveis em tempo de execução.
- A compilação da GUI usa `gui/CMakeLists.txt`, e a do console usa o `Makefile` da raiz. O procedimento testado e as dependências ficam documentados em [`gui/README.md`](../gui/README.md) e no [`README.md`](../README.md).

## 7. Evidências e validações ainda necessárias

**Realizados no Windows durante a integração:** compilação da GUI; abertura do aplicativo; cadastro e login; salvamento e recuperação dos presets após reiniciar; restauração dos filtros e parâmetros; compilação e execução do console com cinco filtros e exportação WAV após corrigir a vinculação do SQLite no Makefile local.

**Ainda não comprovados em uma instalação limpa:** baixar o ZIP da `main` e compilar do zero em outro computador; executar sem ajustes manuais de `PATH`; build Linux; caminhos Unicode; todos os cenários de erro; exclusão repetida de presets; execução de scripts headless. A descrição de um cenário de teste não deve ser confundida com um resultado aprovado.

Para o roteiro e o registro de testes, ver [`gui/TESTES_GUI.md`](../gui/TESTES_GUI.md) e [`gui/TESTES_BANCO_GUI.md`](../gui/TESTES_BANCO_GUI.md).
