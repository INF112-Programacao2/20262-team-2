# 🎧 Na Escuta? — Processador Digital de Áudio

**INF112 — Programação II · Universidade Federal de Viçosa (UFV) · 2026/2**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Interface-Qt%206%20Widgets-41CD52)
![SQLite3](https://img.shields.io/badge/Banco-SQLite3-003B57)
![WAV](https://img.shields.io/badge/%C3%81udio-WAV%20PCM16-orange)

Aplicação acadêmica para **carregar, processar e exportar arquivos WAV**, com filtros de áudio encadeáveis, interface gráfica Qt 6 e persistência de contas e presets em SQLite3. O projeto também inclui um **programa de terminal** para demonstrar o núcleo com uma cadeia de filtros predefinida.

> **Para a apresentação:** baixar o ZIP da branch `main` fornece o **código-fonte**, não um instalador ou executável independente. É necessário ter compilador e bibliotecas instalados. Siga [Como compilar e executar](#-como-compilar-e-executar), começando pela plataforma utilizada. O recurso de processamento em lote por scripts, descrito na proposta original, **não está implementado no `main.cpp` analisado**: não use `--headless` na demonstração sem integrar e testar essa funcionalidade.

## 👥 Integrantes

| Nome | Matrícula | GitHub |
| --- | --- | --- |
| Arthur Saraiva Alves | 124665 | [@arthursaraivadev13](https://github.com/arthursaraivadev13) |
| Caio Guilherme Gonzaga Silvestre | 124679 | [@caioggs-quasedev](https://github.com/caioggs-quasedev) |
| Matheus Borges Nery De Mingo | 124675 | [@matheusdemingo](https://github.com/matheusdemingo) |
| Daniel Martins Teixeira | 124673 | [@DanielMT-UFV](https://github.com/DanielMT-UFV) |
| Rafael Vagner Pinto da Fonseca Souza | 124680 | [@RafaelVagner1F0](https://github.com/RafaelVagner1F0) |

## 📝 Sobre o projeto

O sistema foi idealizado para **tratamento de áudio** em situações de produção musical e como estudo de filtros que podem realçar frequências da fala. Não constitui equipamento médico nem garante melhora de inteligibilidade em todos os áudios.

### Funcionalidades presentes no código

- Leitura de arquivos WAV por `GerenciadorArquivoWav`, com interpretação de chunks RIFF e validação do formato suportado (**PCM de 16 bits**).
- Armazenamento das amostras em memória (`DadosAudio`) com `std::unique_ptr` e tratamento de exceções para erros de arquivo e formato.
- Processamento de filtros em uma `CadeiaFiltros` ordenada (adicionar, remover, mover e executar).
- Exportação de WAV com proteção contra sobrescrita não autorizada.
- **GUI Qt 6 Widgets:** seleção de arquivos, visualização dos metadados e da forma de onda, ajuste de filtros, processamento, exportação e mensagens de erro.
- Reprodução, pausa, continuação e parada quando o módulo **Qt Multimedia** estiver disponível.
- Recorte de áudio por intervalo: manter ou remover trecho selecionado; o recorte é uma ferramenta separada da cadeia de filtros.
- Cadastro e autenticação de usuários e presets por conta, com persistência em **SQLite3**.
- Dois pontos de entrada independentes: `main.cpp` (exemplo de terminal) e `gui/main.cpp` (aplicativo Qt).

### Filtros implementados

| Classe | Efeito |
| --- | --- |
| `FiltroVolume` | Amplifica ou reduz a amplitude do sinal. |
| `FiltroDistorcao` | Aplica distorção controlada. |
| `FiltroEco` | Adiciona repetições com atraso e atenuação. |
| `FiltroGanhoCanal` | Ajusta o ganho de canais separadamente. |
| `FiltroRealceFreq` | Realça uma região de frequências. |
| `FiltroLimpaRuido` | Atenua componentes fora de uma faixa especificada. |
| `FiltroNormalizador` | Normaliza o nível de amplitude, respeitando parâmetros de limite. |
| `FiltroEstereoMono` | Faz os dois canais reproduzirem o mesmo sinal mono (sem alterar necessariamente o número de canais). |

Todos derivam de `FiltroAudio`, que declara `processar(DadosAudio&)`, `get_tipo()` e `get_parametros()` como métodos virtuais puros. `CadeiaFiltros` também deriva de `FiltroAudio` e gerencia seus filtros com `std::unique_ptr`.

### Modos disponíveis

| Modo | Arquivo de entrada do programa | O que faz |
| --- | --- | --- |
| **GUI** | `gui/main.cpp` | Interface gráfica interativa; filtros, recorte, reprodução, contas e presets. |
| **Terminal** | `main.cpp` | Carrega um WAV, aplica **cinco filtros fixos** de exemplo e exporta para outro WAV. Aceita caminhos de entrada/saída como argumentos. |
| **Lote/headless** | — | **Pendente de integração/verificação.** O executável de terminal atual não interpreta scripts `.txt` nem reconhece `--headless`. |

## 🛠️ Dependências

| Item | Necessário para |
| --- | --- |
| Compilador **C++17** (`g++`/MinGW) | Terminal e GUI |
| **GNU Make** e utilitários de shell (`mkdir`, `rm`) | Build com `Makefile` na raiz |
| **SQLite3** (headers, biblioteca e DLL no Windows) | Terminal e GUI |
| **CMake 3.16+** e **Ninja** (ou gerador CMake equivalente) | GUI |
| **Qt 6 Widgets** | GUI |
| **Qt 6 Multimedia** | Reprodução de áudio na GUI; o CMake permite compilar sem ele, mas desabilita o player |

**Importante no Windows:** use um compilador MinGW **compatível com o kit Qt** e a variante correta da biblioteca SQLite3. O SQLite3 instalado no MSYS2 `mingw64` não é automaticamente equivalente à variante `ucrt64` nem às bibliotecas do Visual Studio. Os caminhos abaixo são **exemplos do computador de desenvolvimento**; adapte-os à instalação utilizada na apresentação.

## ▶️ Como compilar e executar

Os comandos devem ser executados **na raiz do repositório extraído**, onde estão `Makefile`, `main.cpp`, `src/`, `include/` e `gui/`. Depois de baixar **Code → Download ZIP** da branch `main`, extraia o arquivo e entre na pasta criada (por exemplo, `20262-team-2-main`).

### A. Linux (Ubuntu/Debian)

Instale as dependências:

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-multimedia-dev libsqlite3-dev
```

**Compilar e executar o programa de terminal:**

```bash
cd 20262-team-2-main
make
./processador_audio data/tipoe2_limpo.wav data/saida/apresentacao_01.wav
```

**Compilar e abrir a GUI:**

```bash
cmake -S gui -B build-gui -G Ninja
cmake --build build-gui --target gui
./build-gui/gui
```

Os comandos Linux acima precisam ser **testados em uma extração limpa** antes da apresentação. A compilação do terminal com a biblioteca SQLite3 já foi reproduzida em Linux na auditoria; a execução da GUI Qt em Linux ainda não foi validada.

### B. Windows — Git Bash, Qt 6.12/MinGW 13.1 e MSYS2

**Ambiente em que os testes foram realizados:** Qt `C:/Qt/6.12.0/mingw_64`, compilador `C:/Qt/Tools/mingw1310_64`, CMake/Ninja do Qt, SQLite3 do MSYS2 `C:/msys64/mingw64` e repositório em `C:/dev`. Para uma máquina diferente, não copie os caminhos sem conferir a instalação. Evite pastas de build com caracteres especiais no caminho caso o Qt MOC apresente dificuldades.

**Compilar a GUI a partir do ZIP:**

```bash
cd /c/dev/20262-team-2-main
export PATH="/c/Qt/Tools/CMake_64/bin:/c/Qt/Tools/Ninja:/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.12.0/mingw_64/bin:$PATH"
cmake -S gui -B /c/dev/NaEscuta-Build-Demo -G Ninja \
  -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64 \
  -DSQLite3_INCLUDE_DIR=C:/msys64/mingw64/include \
  -DSQLite3_LIBRARY=C:/msys64/mingw64/lib/libsqlite3.dll.a
cmake --build /c/dev/NaEscuta-Build-Demo --target gui
```

**Abrir a interface (DLLs no PATH):**

```bash
PATH="/c/Qt/6.12.0/mingw_64/bin:/c/Qt/Tools/mingw1310_64/bin:/c/msys64/mingw64/bin:$PATH" /c/dev/NaEscuta-Build-Demo/gui.exe
```

**Compilar o programa de terminal com GNU Make no ambiente Windows testado:**

```bash
cd /c/dev/20262-team-2-main
mkdir -p /c/dev/NaEscuta-Temp
PATH="/c/msys64/usr/bin:/c/Qt/Tools/mingw1310_64/bin:/c/msys64/mingw64/bin:$PATH" \
/c/msys64/usr/bin/make.exe -e \
TMP="C:/dev/NaEscuta-Temp" TEMP="C:/dev/NaEscuta-Temp" TMPDIR="C:/dev/NaEscuta-Temp" \
EXTRA="-IC:/msys64/mingw64/include -LC:/msys64/mingw64/lib"
```

Esse formato extenso registra exatamente o **contorno necessário no Git Bash utilizado nos testes**: tornar o Make acessível, configurar o compilador/biblioteca e fornecer uma pasta gravável para arquivos temporários. Em um MSYS2/MinGW corretamente configurado, a intenção é usar simplesmente `make`; isso ainda deve ser verificado na máquina da apresentação.

**Executar o programa de terminal:**

```bash
PATH="/c/Qt/Tools/mingw1310_64/bin:/c/msys64/mingw64/bin:$PATH" \
./processador_audio.exe data/tipoe2_limpo.wav data/saida/apresentacao_01.wav
```

Se a saída já existir, escolha outro nome (por exemplo, `apresentacao_02.wav`). A exportação recusa sobrescrever um arquivo existente sem autorização. Não exclua arquivos de teste de outra pessoa.

### C. Regras do Makefile

| Comando | Finalidade |
| --- | --- |
| `make` | Compila o executável de terminal `processador_audio` (não abre a GUI). |
| `make run` | Compila e executa o exemplo de terminal com os caminhos padrão, podendo falhar caso a saída já exista. |
| `make debug` | Tenta gerar a versão de depuração com sanitizadores; depende do suporte do compilador. |
| `make clean` | Remove objetos e executáveis gerados pelo Makefile. Não remove o build da GUI. |
| `cmake -S gui -B build-gui -G Ninja` | Configura o projeto Qt/CMake; no Windows, use o prefixo Qt e SQLite3 se necessário. |
| `cmake --build build-gui --target gui` | Compila a interface (quando o build é `build-gui`). |

No Windows, `./processador_audio.exe` e `./build-gui/gui.exe` dependem de bibliotecas presentes no `PATH`. **Compilar não significa distribuir um executável autônomo.**

## 🧱 Arquitetura e principais classes

```mermaid
classDiagram
    class CabecalhoWav
    class DadosAudio
    class GerenciadorArquivoWav
    class CortadorAudio
    class FiltroAudio {
      <<abstract>>
      +processar(DadosAudio&)*
      +get_tipo()*
      +get_parametros()*
    }
    class CadeiaFiltros
    class FiltroVolume
    class FiltroDistorcao
    class FiltroEco
    class FiltroGanhoCanal
    class FiltroRealceFreq
    class FiltroLimpaRuido
    class FiltroNormalizador
    class FiltroEstereoMono
    class FabricaFiltros
    class GerenciadorBancoDados
    class InterfaceGrafica
    class ReprodutorAudio
    class VisualizacaoOnda

    DadosAudio *-- CabecalhoWav
    GerenciadorArquivoWav ..> DadosAudio : carrega/exporta
    CortadorAudio ..> DadosAudio : recorta
    FiltroAudio ..> DadosAudio : processa
    FiltroAudio <|-- CadeiaFiltros
    FiltroAudio <|-- FiltroVolume
    FiltroAudio <|-- FiltroDistorcao
    FiltroAudio <|-- FiltroEco
    FiltroAudio <|-- FiltroGanhoCanal
    FiltroAudio <|-- FiltroRealceFreq
    FiltroAudio <|-- FiltroLimpaRuido
    FiltroAudio <|-- FiltroNormalizador
    FiltroAudio <|-- FiltroEstereoMono
    CadeiaFiltros *-- FiltroAudio : possui unique_ptr
    FabricaFiltros ..> FiltroAudio : cria
    GerenciadorBancoDados ..> CadeiaFiltros : persiste/reconstroi
    InterfaceGrafica ..> GerenciadorArquivoWav
    InterfaceGrafica ..> CadeiaFiltros
    InterfaceGrafica ..> GerenciadorBancoDados
    InterfaceGrafica ..> ReprodutorAudio
    InterfaceGrafica ..> VisualizacaoOnda
```

**Responsabilidades:**

- **`CabecalhoWav`** representa os metadados WAV; **`DadosAudio`** mantém cabeçalho e amostras PCM16 em RAM.
- **`GerenciadorArquivoWav`** lê/exporta WAV e lança exceções específicas; **`CortadorAudio`** manipula intervalos de amostras.
- **`FiltroAudio`** define a interface polimórfica; os filtros concretos implementam os efeitos; **`CadeiaFiltros`** organiza e possui os objetos com `std::unique_ptr`, liberando-os automaticamente.
- **`FabricaFiltros`** reconstrói tipos de filtro a partir de parâmetros; **`GerenciadorBancoDados`** gerencia SQLite3, autenticação e presets com instruções SQL preparadas.
- **`InterfaceGrafica`** coordena o fluxo de edição no Qt; **`ReprodutorAudio`** usa Qt Multimedia; **`VisualizacaoOnda`** desenha amostras e os marcadores de recorte. `catalogo_filtros` e `ponte_filtros` adaptam parâmetros visuais às classes do núcleo.
- As hierarquias de exceções em `include/excecoes_WAV.hpp` e `include/excecoes_banco.hpp` comunicam problemas sem encerrar abruptamente a GUI.

Veja também [`docs/interface-gui.md`](docs/interface-gui.md), [`gui/README.md`](gui/README.md) e os **User Stories e Cartões CRC** em `docs/` (alguns desses documentos ainda precisam ser atualizados para refletir a integração final).

## 📚 Histórias do usuário e estado conhecido

| # | Objetivo | Situação |
| --- | --- | --- |
| 1 | Carregar e validar WAV | Implementado; validar formatos inválidos no roteiro final. |
| 2 | Exportar o resultado | Implementado e testado com o console. |
| 3 | Tratar memória com segurança | Uso de RAII/`unique_ptr`; testes de carga e sanitizadores ainda recomendados. |
| 4 | Aplicar efeitos musicais | Volume, Distorção e Eco implementados. |
| 5 | Aplicar filtros de acessibilidade | Realce de frequência e limpeza de ruído implementados. |
| 6 | Encadear filtros | Implementado no núcleo e na GUI. |
| 7 | Processamento em lote por script | **Não implementado/verificado no executável de terminal atual.** |
| 8 | Interface gráfica | Integrada à `main`; compilada e executada no Windows. |
| 9 | Contas e presets | Cadastro, login, salvamento, reinício e restauração testados no Windows. |

Os critérios de aceitação originais não foram modificados; o estado acima reflete **as verificações disponíveis**, não uma declaração de aprovação de todos os testes.

## 📁 Estrutura do repositório

```text
20262-team-2-main/
├── Makefile                  # build do executável de terminal
├── README.md                 # este documento
├── main.cpp                  # exemplo de execução pelo terminal
├── include/                  # classes, filtros, exceções e banco: cabeçalhos
├── src/                      # implementação do núcleo
│   └── filtros/              # filtros e cadeia de processamento
├── gui/                      # Qt6: interface, player, onda, presets e CMakeLists.txt
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── interfacegrafica.cpp
│   ├── assets/
│   └── README.md
├── data/                     # WAVs de exemplo
│   └── saida/                # resultados de processamento
└── docs/                     # requisitos/CRC e documentação de integração
```

## ✅ O que foi testado e o que falta validar

**Confirmado no ambiente de desenvolvimento (02/12/2026):** compilação do terminal por GNU Make com SQLite3; execução do console com cinco filtros, exportação de WAV e código de saída `0`; compilação da GUI Qt com CMake/Ninja; abertura da GUI no Windows; cadastro/login; salvamento e recuperação de presets depois de reiniciar; integração da GUI à `main` via PR #1.

**Ainda precisa de validação antes da apresentação:** download de ZIP novo da `main` e build a partir de pasta limpa; funcionamento na máquina do professor; todos os casos de teste em [`gui/TESTES_GUI.md`](gui/TESTES_GUI.md); opção de reprodução com Qt Multimedia instalado; cenários de sobrescrita/arquivos inválidos; eventual implementação da história 7.

### Limitações e cuidados

- **WAV:** o núcleo trabalha com PCM 16 bits; outros formatos/codificações podem ser rejeitados. O formato `OGG` não é entrada suportada pelo processador WAV.
- **Login:** senhas são atualmente armazenadas em texto simples no banco; **utilize somente contas de demonstração**.
- **Presets:** armazenam a ordem e os parâmetros dos filtros, mas não o recorte visual. A GUI rejeita parâmetros que não consiga representar fielmente nos controles.
- **SQLite:** a conexão ativa `PRAGMA foreign_keys = ON` para respeitar as relações com `ON DELETE CASCADE`. A exclusão e a integridade devem ser verificadas novamente na validação manual de entrega.
- **Persistência local:** a base é criada no diretório de dados do aplicativo/usuário (`QStandardPaths::AppDataLocation`), não acompanha o ZIP e deve ser recriada por cadastro na apresentação.
- **Lote/headless:** não anuncie suporte a scripts `.txt` até implementar, integrar e testar o parser.

## 🎓 Roteiro sugerido para a apresentação

1. Extrair o ZIP da `main` e mostrar `README.md`, `src/`, `include/`, `gui/` e `Makefile`.
2. Compilar o programa de terminal e executar com **nome novo para a saída**.
3. Compilar a GUI Qt com CMake e abrir a janela.
4. Carregar um WAV de exemplo, visualizar a onda, selecionar filtros e processar.
5. Reproduzir o áudio (com Qt Multimedia), recortar um trecho e exportar o resultado.
6. Cadastrar usuário fictício, salvar preset, fechar/reabrir, autenticar e restaurar a cadeia.
7. Explicar POO, classe abstrata, herança, polimorfismo, `unique_ptr`, exceções, WAV e SQLite3, apontando os arquivos no repositório.

**Antes da demonstração, execute todos os passos em uma extração limpa**, e confirme quais requisitos efetivamente serão avaliados pelo professor.

---
Projeto final de **INF112 — Programação II**, Universidade Federal de Viçosa (UFV).
