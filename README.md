# 🎧 Na Escuta? — Processador Digital de Áudio

**INF112 — Programação II · Universidade Federal de Viçosa (UFV) · 2026/2**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Interface-Qt%206%20Widgets-41CD52)
![SQLite3](https://img.shields.io/badge/Banco-SQLite3-003B57)
![WAV](https://img.shields.io/badge/%C3%81udio-WAV%20PCM16-orange)

Aplicação acadêmica para **carregar, processar e exportar arquivos WAV**, com filtros de áudio encadeáveis, interface gráfica Qt 6, **processamento em lote via scripts (modo headless)** e persistência de contas e presets em SQLite3.

> **Observação:** baixar o ZIP da branch `main` fornece o **código-fonte**, não um instalador ou executável independente. É necessário ter compilador e bibliotecas instalados. Siga [Como compilar e executar](#-como-compilar-e-executar), começando pela plataforma utilizada.

## 👥 Integrantes

| Nome | Matrícula | GitHub |
| --- | --- | --- |
| Arthur Saraiva Alves | 124665 | [@arthursaraivadev13](https://github.com/arthursaraivadev13) |
| Caio Guilherme Gonzaga Silvestre | 124679 | [@caioggs-quasedev](https://github.com/caioggs-quasedev) |
| Matheus Borges Nery De Mingo | 124675 | [@matheusdemingo](https://github.com/matheusdemingo) |
| Daniel Martins Teixeira | 124673 | [@DanielMT-UFV](https://github.com/DanielMT-UFV) |
| Rafael Vagner Pinto da Fonseca Souza | 124680 | [@RafaelVagner1F0](https://github.com/RafaelVagner1F0) |

## 📝 Sobre o projeto

O sistema foi idealizado para **tratamento de áudio** em situações de produção musical (efeitos criativos como distorção, eco, normalização e corte) e como estudo de filtros de acessibilidade auditiva que realçam faixas de frequência da fala, equilibram canais e atenuam ruídos. Não constitui equipamento médico nem garante melhora de inteligibilidade em todos os áudios.

### Funcionalidades presentes no código

- Leitura de arquivos WAV por `GerenciadorArquivoWav`, com interpretação de chunks RIFF e validação do formato suportado (**PCM de 16 bits**).
- Armazenamento das amostras em memória (`DadosAudio`) com `std::unique_ptr` e tratamento de exceções para erros de arquivo e formato.
- Processamento de filtros em uma `CadeiaFiltros` ordenada (adicionar, remover, mover e executar).
- Exportação de WAV com proteção contra sobrescrita não autorizada.
- **GUI Qt 6 Widgets:** seleção de arquivos, visualização dos metadados e da forma de onda, ajuste de filtros, processamento, exportação e mensagens de erro.
- Reprodução, pausa, continuação e parada quando o módulo **Qt Multimedia** estiver disponível.
- Recorte de áudio por intervalo: manter ou remover trecho selecionado.
- **Modo headless (lote) via scripts `.txt`:** carregamento, encadeamento de filtros, exportação, autenticação de usuários e gerenciamento de presets no banco de dados via terminal (`--headless`).
- Cadastro e autenticação de usuários e presets por conta, com persistência em **SQLite3**.
- Dois pontos de entrada independentes: `main.cpp` (terminal / modo headless) e `gui/main.cpp` (aplicativo Qt).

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
| `FiltroCortador` | Mantém apenas o trecho `[inicio_ms, fim_ms)` e atualiza o cabeçalho WAV. |

Todos derivam de `FiltroAudio`, que declara `processar(DadosAudio&)`, `get_tipo()` e `get_parametros()` como métodos virtuais puros. `CadeiaFiltros` também deriva de `FiltroAudio` e gerencia seus filtros com `std::unique_ptr`.

### Modos disponíveis

| Modo | Arquivo de entrada do programa | O que faz |
| --- | --- | --- |
| **GUI** | `gui/main.cpp` | Interface gráfica interativa; filtros, recorte, reprodução, contas e presets. |
| **Terminal** | `main.cpp` | Carrega um WAV, aplica cadeia de exemplo e exporta para outro WAV. Aceita caminhos de entrada/saída como argumentos. |
| **Lote / Headless** | `main.cpp` (`--headless`) | Lê um script `.txt` com comandos de banco de dados, carregamento de WAV, aplicação de filtros/presets e exportação em lote. |

## 🛠️ Dependências

| Item | Necessário para |
| --- | --- |
| Compilador **C++17** (`g++`/MinGW) | Terminal, Headless e GUI |
| **GNU Make** e utilitários de shell (`mkdir`, `rm`) | Build com `Makefile` na raiz |
| **SQLite3** (headers, biblioteca e DLL no Windows) | Terminal, Headless e GUI |
| **CMake 3.16+** e **Ninja** (ou gerador CMake equivalente) | GUI |
| **Qt 6 Widgets** | GUI |
| **Qt 6 Multimedia** | Reprodução de áudio na GUI; o CMake permite compilar sem ele, mas desabilita o player |

**Importante no Windows:** use um compilador MinGW **compatível com o kit Qt** e a variante correta da biblioteca SQLite3. O SQLite3 instalado no MSYS2 `mingw64` não é automaticamente equivalente à variante `ucrt64` nem às bibliotecas do Visual Studio. Os caminhos abaixo são **exemplos do computador de desenvolvimento**; adapte-os à instalação utilizada na apresentação.

## ▶️ Como compilar e executar

### 1. Comece pela pasta que você baixou — sem precisar criar `C:\dev`

1. No [repositório do projeto](https://github.com/INF112-Programacao2/20262-team-2), selecione **Code → Download ZIP** na branch `main`.
2. Abra a pasta **Downloads** e extraia `20262-team-2-main.zip` (no Windows, **Extrair tudo**). A pasta extraída normalmente será **`20262-team-2-main`**.
3. Abra um terminal **dentro da pasta extraída**, que contém `README.md`, `Makefile`, `main.cpp`, `modo_headless.cpp`, `gui/`, `include/` e `src/`. **Não execute os comandos dentro do próprio arquivo `.zip`**.

**Windows — abra o Git Bash / terminal MSYS2 e entre na pasta que está em Downloads:**

```bash
cd "$HOME/Downloads/20262-team-2-main"
pwd
ls Makefile gui/CMakeLists.txt data/tipoe2_limpo.wav
```

**Linux — abra o terminal e entre na pasta extraída em Downloads:**

```bash
cd "$HOME/Downloads/20262-team-2-main"
pwd
ls Makefile gui/CMakeLists.txt data/tipoe2_limpo.wav
```

Se o `cd` falhar, abra o gerenciador de arquivos e localize a pasta que **contém o `Makefile`**; copie o caminho dessa pasta e use `cd "CAMINHO_DA_PASTA"`. Em alguns computadores a pasta Downloads pode estar em outro local ou o descompactador pode criar uma pasta adicional. `pwd` deve mostrar a pasta do projeto, e `ls` deve encontrar os três arquivos. **Não há obrigação de mover o projeto para `C:\dev`**, nem de usar `git clone`.

> **Antes de começar:** o ZIP do GitHub contém o **código-fonte**. É necessário instalar as ferramentas indicadas abaixo para compilar; a GUI também exige uma sessão gráfica (Windows/Linux desktop). Após entrar na pasta acima, permaneça nela para os comandos seguintes.

### 2. Linux — Ubuntu/Debian, Fedora e Arch Linux

Instale os pacotes correspondentes à sua distribuição. Basta executar **um** dos blocos abaixo (não todos). Requer conexão com a internet e permissões de administrador para instalar as dependências.

**Ubuntu/Debian (versões com Qt 6 disponível):**

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build libsqlite3-dev qt6-base-dev qt6-multimedia-dev
```

**Fedora:**

```bash
sudo dnf install -y gcc-c++ make cmake ninja-build sqlite-devel qt6-qtbase-devel qt6-qtmultimedia-devel
```

**Arch Linux / derivados que usam `pacman`:**

```bash
sudo pacman -S --needed base-devel cmake ninja sqlite qt6-base qt6-multimedia qt6-wayland
```

Depois da instalação, com o terminal **na raiz extraída do projeto** (`pwd` deve terminar em `20262-team-2-main`):

**Compilar o programa de terminal/headless e processar um WAV de exemplo:**

```bash
make -j2
mkdir -p data/saida
SAIDA="data/saida/apresentacao_linux_$(date +%Y%m%d_%H%M%S).wav"
./processador_audio data/tipoe2_limpo.wav "$SAIDA"
ls -lh "$SAIDA"

# Ou executar via script em lote (modo headless):
./processador_audio --headless script.txt
```

**Compilar e abrir a interface gráfica Qt:**

```bash
cmake -S gui -B build-gui -G Ninja
cmake --build build-gui --target gui --parallel 2
./build-gui/gui
```

A GUI precisa de **ambiente gráfico** e de Qt 6 Widgets; Qt Multimedia habilita a reprodução de áudio. Em distribuições com Wayland, pode ser necessário instalar também o pacote do plugin Wayland do Qt (por exemplo, `qt6-wayland` em Ubuntu ou Arch, ou o equivalente da distribuição). Se o programa compilar, mas não abrir por erro do plugin `xcb`/`wayland`, verifique os plugins Qt e a sessão gráfica antes de alterar o código.

### 3. Windows — executar direto da pasta Downloads (Git Bash/MSYS2 + Qt/MinGW)

**Ferramentas necessárias para compilar:**

- [Qt 6 (instalador oficial)](https://www.qt.io/download-qt-installer-oss): instalar **Qt Widgets** (Qt Base), **Qt Multimedia**, o kit **MinGW 64 bits** compatível, CMake e Ninja. No ambiente efetivamente testado: Qt `6.12.0/mingw_64`, MinGW `13.1` e ferramentas em `C:/Qt/Tools/`.
- [MSYS2](https://www.msys2.org/): abrir o terminal **MSYS2 MINGW64** para instalar SQLite3 com `pacman -S --needed mingw-w64-x86_64-sqlite3`. O `pacman` **não funciona necessariamente no Git Bash comum**; isso não significa que SQLite3 esteja ausente. A biblioteca de `C:/msys64/mingw64` deve ser compatível com o compilador MinGW escolhido.
- **Git Bash** (do [Git for Windows](https://git-scm.com/downloads/win)) ou um terminal MSYS2 configurado, para usar os comandos Bash abaixo. Eles **não são comandos PowerShell ou CMD**.

**Passo A — abra Git Bash e entre na pasta extraída**, sem mover o projeto:

```bash
cd "$HOME/Downloads/20262-team-2-main"
ls Makefile gui/CMakeLists.txt data/tipoe2_limpo.wav
```

**Passo B — configure os caminhos do ambiente testado.** Os exemplos abaixo consideram Qt em `C:/Qt`, MSYS2 em `C:/msys64` e o kit MinGW `13.1`. Se você instalou em outro lugar, substitua esses caminhos. O diretório temporário e a pasta de compilação da GUI serão criados **no seu diretório pessoal**, sem mover os fontes para `C:/dev`.

```bash
mkdir -p "$HOME/NaEscuta-Temp"
TEMP_WIN="$(cygpath -m "$HOME/NaEscuta-Temp")"
export PATH="/c/Qt/Tools/CMake_64/bin:/c/Qt/Tools/Ninja:/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.12.0/mingw_64/bin:/c/msys64/mingw64/bin:/c/msys64/usr/bin:$PATH"
export TMP="$TEMP_WIN"
export TEMP="$TEMP_WIN"
export TMPDIR="$TEMP_WIN"

g++ --version | head -n 1
cmake --version | head -n 1
ninja --version
ls /c/msys64/mingw64/include/sqlite3.h /c/msys64/mingw64/lib/libsqlite3.dll.a
```

Se alguma verificação falhar, ajuste a instalação/caminho **antes** de compilar. Em particular, `C:/msys64/mingw64` e `C:/msys64/ucrt64` não são intercambiáveis sem verificar a compatibilidade das bibliotecas.

**Passo C — compilar e executar o programa de terminal / headless:**

```bash
make -j2 \
  TMP="$TEMP_WIN" TEMP="$TEMP_WIN" TMPDIR="$TEMP_WIN" \
  EXTRA="-IC:/msys64/mingw64/include -LC:/msys64/mingw64/lib -pipe"

mkdir -p data/saida
SAIDA="data/saida/apresentacao_windows_$(date +%Y%m%d_%H%M%S).wav"
./processador_audio.exe data/tipoe2_limpo.wav "$SAIDA"
ls -lh "$SAIDA"

# Ou via script em lote (modo headless):
./processador_audio.exe --headless script.txt
```

**Passo D — compilar e executar a GUI**, ainda na pasta `20262-team-2-main` extraída:

```bash
cmake -S gui -B "$HOME/NaEscuta-Build-GUI" -G Ninja \
  -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64 \
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe \
  -DCMAKE_CXX_FLAGS=-pipe \
  -DSQLite3_INCLUDE_DIR=C:/msys64/mingw64/include \
  -DSQLite3_LIBRARY=C:/msys64/mingw64/lib/libsqlite3.dll.a

cmake --build "$HOME/NaEscuta-Build-GUI" --target gui --parallel 2
"$HOME/NaEscuta-Build-GUI/gui.exe"
```

Esse é o **mesmo conjunto de dependências e parâmetros que concluiu a compilação da GUI no Windows do desenvolvimento**. Para abrir a GUI, mantenha o terminal aberto, pois o `PATH` contém as DLLs de Qt, MinGW e SQLite3.

### 4. Comandos úteis e verificações

| Comando (na raiz do projeto) | Função |
| --- | --- |
| `make` | Compila `processador_audio` (console/headless; não abre a GUI). |
| `./processador_audio --headless script.txt` | Executa o processamento em lote a partir de um arquivo de comandos `.txt`. |
| `make run` | Executa a cadeia fixa com nomes padrão (pode falhar se a saída já existir). |
| `make clean` | Remove os arquivos de build do console, não o CMake/Qt. |
| `cmake -S gui -B build-gui -G Ninja` | Configura a GUI no Linux; Windows usa os caminhos da seção 3. |
| `cmake --build build-gui --target gui` | Compila a GUI quando o diretório é `build-gui`. |
| `./build-gui/gui` | Abre a GUI no Linux com bibliotecas instaladas. |

**Se não encontrar `Makefile`**: você está no diretório errado; volte à etapa 1. **Se `cmake` não encontrar Qt6 ou SQLite3**: instale os pacotes de desenvolvimento e verifique o caminho. **Se `gui.exe` não abrir no Windows**: confira DLLs e `PATH`. **Se a exportação acusar arquivo existente**: use outro nome de saída. **Não execute o build no próprio arquivo ZIP.**

---

## 📝 Exemplo de script em lote (Modo Headless)

Linhas vazias e comentários iniciados com `#` são ignorados.

### Comandos de áudio e filtros

- `carregar <caminho_entrada.wav>` — carrega um arquivo `.wav` na memória e reinicia a cadeia de filtros atual.
- `filtro <nome> [parametros...]` — adiciona um filtro à cadeia de processamento:
  - `volume <multiplicador>` (ex.: `filtro volume 1.2`)
  - `normalizador [alvo] [ganho_max_db]` (ex.: `filtro normalizador` ou `filtro normalizador 0.9 30`)
  - `cortador <inicio_ms> [fim_ms]` (ex.: `filtro cortador 0 2000`)
  - `distorcao <drive> <limite> <reducao_saida>` (ex.: `filtro distorcao 2.0 0.8 0.9`)
  - `eco <atraso_ms> <repeticao>` (ex.: `filtro eco 500 0.5`)
  - `realce_frec <freq_central_hz> <ganho_db> [largura_faixa]` (ex.: `filtro realce_frec 1000 6`)
  - `limpa_ruido [corte_grave_hz corte_agudo_hz]` (ex.: `filtro limpa_ruido`)
  - `estereo_mono` (ex.: `filtro estereo_mono`)
  - `ganho_canal <ganho_esquerdo_db> <ganho_direito_db>` (ex.: `filtro ganho_canal 3.0 -2.0`)
- `exportar <caminho_saida.wav> [sobrescrever]` — aplica os filtros da cadeia em sequência e grava o arquivo resultante.

### Comandos de banco de dados e presets

- `banco <caminho_banco.db>` — abre ou cria o banco SQLite (aceita `:memory:` para banco temporário em RAM).
- `cadastrar_usuario <usuario> <senha>` — cadastra um novo usuário no banco (1 a 50 caracteres).
- `login <usuario> <senha>` — autentica o usuário e inicia a sessão no script.
- `salvar_preset <nome_preset>` — salva a cadeia de filtros atual como um preset do usuário autenticado.
- `carregar_preset <nome_preset>` — substitui a cadeia de filtros atual pelos filtros salvos no preset.
- `listar_presets` — lista no terminal os presets salvos do usuário autenticado.
- `excluir_preset <nome_preset>` — remove um preset salvo do usuário autenticado.

### Exemplo 1: processamento direto

```text
# Exemplo de processamento em lote
carregar data/tipoe2_limpo.wav
filtro cortador 0 2000
filtro limpa_ruido
filtro eco 500 0.5
filtro normalizador
exportar data/saida_headless.wav sobrescrever
```

Saída esperada no terminal:

```text
Arquivo carregado: data/tipoe2_limpo.wav
Arquivo exportado: data/saida_headless.wav (4 filtro(s) aplicado(s))
Resumo: 4 filtro(s) aplicado(s) com sucesso, 0 falha(s).
```

### Exemplo 2: autenticação e uso de presets

```text
# Abre o banco e autentica o usuario
banco :memory:
cadastrar_usuario daniel 1234
login daniel 1234

# Monta e salva um preset
filtro limpa_ruido
filtro volume 1.3
salvar_preset voz_limpa
listar_presets

# Carrega um audio, aplica o preset salvo e exporta
carregar data/tipoe2_limpo.wav
carregar_preset voz_limpa
exportar data/saida_preset.wav sobrescrever
```

---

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
    class FiltroCortador
    class FabricaFiltros
    class GerenciadorBancoDados
    class ModoHeadless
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
    FiltroAudio <|-- FiltroCortador
    CadeiaFiltros *-- FiltroAudio : possui unique_ptr
    FabricaFiltros ..> FiltroAudio : cria
    GerenciadorBancoDados ..> CadeiaFiltros : persiste/reconstroi
    ModoHeadless ..> GerenciadorArquivoWav
    ModoHeadless ..> CadeiaFiltros
    ModoHeadless ..> GerenciadorBancoDados
    ModoHeadless ..> FabricaFiltros
    InterfaceGrafica ..> GerenciadorArquivoWav
    InterfaceGrafica ..> CadeiaFiltros
    InterfaceGrafica ..> GerenciadorBancoDados
    InterfaceGrafica ..> ReprodutorAudio
    InterfaceGrafica ..> VisualizacaoOnda
```

**Responsabilidades:**

- **`CabecalhoWav`** representa os metadados WAV; **`DadosAudio`** mantém cabeçalho e amostras PCM16 em RAM.
- **`GerenciadorArquivoWav`** lê/exporta WAV e lança exceções específicas; **`CortadorAudio`** e **`FiltroCortador`** manipulam intervalos de amostras.
- **`FiltroAudio`** define a interface polimórfica; os filtros concretos implementam os efeitos; **`CadeiaFiltros`** organiza e possui os objetos com `std::unique_ptr`, liberando-os automaticamente.
- **`FabricaFiltros`** reconstrói tipos de filtro a partir de parâmetros; **`GerenciadorBancoDados`** gerencia SQLite3, autenticação e presets com instruções SQL preparadas.
- **`ModoHeadless`** interpreta scripts `.txt`, gerencia sessão/presets no banco SQLite3 e executa o processamento em lote pelo terminal.
- **`InterfaceGrafica`** coordena o fluxo de edição no Qt; **`ReprodutorAudio`** usa Qt Multimedia; **`VisualizacaoOnda`** desenha amostras e os marcadores de recorte. `catalogo_filtros` e `ponte_filtros` adaptam parâmetros visuais às classes do núcleo.
- As hierarquias de exceções em `include/excecoes_WAV.hpp` e `include/excecoes_banco.hpp` comunicam problemas sem encerrar abruptamente a aplicação.

Veja também [`docs/interface-gui.md`](docs/interface-gui.md), [`gui/README.md`](gui/README.md) e os **User Stories e Cartões CRC** em `docs/`.

## 📚 Histórias do usuário e estado conhecido

| # | Objetivo | Situação |
| --- | --- | --- |
| 1 | Carregar e validar WAV | Implementado; validar formatos inválidos no roteiro final. |
| 2 | Exportar o resultado | Implementado e testado com o console. |
| 3 | Tratar memória com segurança | Uso de RAII/`unique_ptr`; testes de carga e sanitizadores ainda recomendados. |
| 4 | Aplicar efeitos musicais | Volume, Distorção e Eco implementados. |
| 5 | Aplicar filtros de acessibilidade | Realce de frequência e limpeza de ruído implementados. |
| 6 | Encadear filtros | Implementado no núcleo e na GUI. |
| 7 | Processamento em lote por script | Implementado e testado via `--headless`, incluindo sessão e presets em SQLite3. |
| 8 | Interface gráfica | Integrada à `main`; compilada e executada no Windows. |
| 9 | Contas e presets | Cadastro, login, salvamento, reinício e restauração testados no Windows e no modo headless. |

## 📁 Estrutura do repositório

```text
20262-team-2-main/
├── Makefile                  # build do executável de terminal/headless
├── README.md                 # este documento
├── main.cpp                  # ponto de entrada (terminal e --headless)
├── modo_headless.hpp         # interface do interpretador de scripts em lote
├── modo_headless.cpp         # implementação do modo headless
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

Projeto final de **INF112 — Programação II**, Universidade Federal de Viçosa (UFV).