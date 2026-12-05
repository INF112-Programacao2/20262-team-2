# 🎧 Na Escuta? — Processador Digital de Áudio

**INF112 — Programação II · Universidade Federal de Viçosa (UFV) · 2026/2**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Interface-Qt%206%20Widgets-41CD52)
![SQLite3](https://img.shields.io/badge/Banco-SQLite3-003B57)
![WAV](https://img.shields.io/badge/%C3%81udio-WAV%20PCM16-orange)

Processador digital de áudio para **carregar, processar e exportar arquivos WAV**, com filtros de áudio encadeáveis, **interface gráfica Qt 6**, **modo headless (processamento em lote por scripts `.txt`)** e persistência de contas e presets em SQLite3. O núcleo (leitura/escrita de WAV, filtros, cadeia e banco) é compartilhado pelos três modos de uso: GUI, terminal e headless.

> **Execução simplificada:** o ZIP da `main` contém o código-fonte e os scripts de preparação. No Windows, abra `executar-windows.cmd`; no Linux, use `bash executar.sh`. Eles verificam dependências e compilam o programa, mas **não são um executável independente**. Veja [Como compilar e executar](#-como-compilar-e-executar).

## 👥 Integrantes

| Nome | Matrícula | GitHub |
| --- | --- | --- |
| Arthur Saraiva Alves | 124665 | [@arthursaraivadev13](https://github.com/arthursaraivadev13) |
| Caio Guilherme Gonzaga Silvestre | 124679 | [@caioggs-quasedev](https://github.com/caioggs-quasedev) |
| Matheus Borges Nery De Mingo | 124675 | [@matheusdemingo](https://github.com/matheusdemingo) |
| Daniel Martins Teixeira | 124673 | [@DanielMT-UFV](https://github.com/DanielMT-UFV) |
| Rafael Vagner Pinto da Fonseca Souza | 124680 | [@RafaelVagner1F0](https://github.com/RafaelVagner1F0) |

## 📝 Sobre o projeto

O sistema foi idealizado para **tratamento de áudio** em duas frentes: produção musical (efeitos criativos como distorção, eco, normalização e corte) e estudo de filtros que podem **realçar frequências da fala**, equilibrar os canais e atenuar ruído. Não constitui equipamento médico nem garante melhora de inteligibilidade em todos os áudios.

### Funcionalidades presentes no código

- **Leitura de WAV** por `GerenciadorArquivoWav`, percorrendo os *chunks* RIFF: o chunk `fmt ` é interpretado e chunks extras (`LIST`, `id3`, `fact`, `bext` etc.) são ignorados até o `data`. Isso permite abrir arquivos gerados por Audacity ou ffmpeg, cujo `data` não começa no byte 44. Também aceita `WAVE_FORMAT_EXTENSIBLE` com subformato PCM.
- **Validação do formato:** somente **PCM de 16 bits** é suportado; arquivos truncados, sem `fmt `/`data`, com taxa 0 Hz ou com tamanho de dados incompatível com o frame são rejeitados com exceções específicas.
- Armazenamento das amostras em memória (`DadosAudio`) com `std::unique_ptr` e tratamento de exceções para erros de arquivo e de formato.
- **Cadeia de filtros** (`CadeiaFiltros`) ordenada: adicionar, remover, mover, limpar e executar.
- **Exportação de WAV** com proteção contra sobrescrita não autorizada.
- **GUI Qt 6 Widgets:** seleção de arquivo, metadados do WAV, formas de onda (original e processada), edição de filtros na cadeia, processamento, exportação, mensagens de erro e identidade visual própria.
- **Reprodução** (original e processada), pausa, continuação e parada quando o módulo Qt Multimedia estiver disponível.
- **Recorte de áudio** na GUI: manter ou remover o trecho selecionado por alças arrastáveis na onda. Na GUI o recorte é uma ferramenta separada da cadeia (executada antes dela).
- **Modo headless:** script `.txt` com comandos para carregar WAV, montar a cadeia, exportar e gerenciar usuários e presets, sem interface gráfica.
- **Cadastro e autenticação de usuários e presets por conta**, persistidos em SQLite3 com instruções SQL preparadas, nomes de usuário únicos e presets exclusivos de cada conta.
- Dois pontos de entrada: `main.cpp` (terminal e `--headless`) e `gui/main.cpp` (aplicativo Qt), oferecendo três modos de uso.

### Filtros implementados

| Classe | Efeito |
| --- | --- |
| `FiltroVolume` | Amplifica ou reduz a amplitude do sinal por um multiplicador. |
| `FiltroDistorcao` | Distorção controlada, com intensidade (*drive*), limite de achatamento (0 a 1) e redução do volume de saída (0 a 1). |
| `FiltroEco` | Eco com realimentação: atraso em ms (até 2000) e fração repetida (0 a 0,95). Mantém a duração original; a cauda que passaria do fim é cortada. |
| `FiltroGanhoCanal` | Ganho em dB separado para o canal esquerdo e o direito (−24 a +24 dB). Só atua em áudio estéreo. |
| `FiltroRealceFreq` | Realça (ou atenua) uma faixa em torno de uma frequência central, com ganho em dB (limite de segurança de 24 dB). |
| `FiltroLimpaRuido` | Passa-alta seguido de passa-baixa; por padrão mantém 300 Hz a 3400 Hz, a faixa típica da fala, e atenua o que está fora dela. |
| `FiltroNormalizador` | Aplica um único ganho que leva o pico do áudio ao nível-alvo (0 a 1), com limite de amplificação em dB (até 40) para não ampliar áudios quase silenciosos. |
| `FiltroEstereoMono` | Substitui os dois canais pela média deles. O arquivo continua com 2 canais (agora idênticos), então o cabeçalho não muda. |

### Funcionalidade adicional

| Classe | Efeito |
| --- | --- |
| `CortadorAudio` | Mantém apenas o trecho `[inicio_ms, fim_ms)` e atualiza o cabeçalho WAV; sem `fim_ms`, corta até o fim. Usado na GUI e, por meio de `AdaptadorCortador`, no headless. |

Os filtros da tabela derivam de `FiltroAudio`, que declara `processar(DadosAudio&)`, `get_tipo()` e `get_parametros()` como métodos virtuais puros. `CadeiaFiltros` também deriva dessa classe e mantém os filtros usando `std::unique_ptr`. `CortadorAudio` **não** herda de `FiltroAudio`; a integração com a cadeia é realizada por `AdaptadorCortador`, em `src/filtros/fabrica_filtros.cpp`. Parâmetros inválidos podem gerar `std::invalid_argument`.

### Modos disponíveis

| Modo | Arquivo de entrada do programa | O que faz |
| --- | --- | --- |
| **GUI** | `gui/main.cpp` | Interface gráfica interativa; filtros, recorte, reprodução, contas e presets. |
| **Terminal** | `main.cpp` | Carrega um WAV, aplica **cinco filtros fixos** de exemplo (limpa ruído, realce de frequência, volume, eco e distorção) e exporta para outro WAV. Aceita caminhos de entrada/saída como argumentos. |
| **Headless (lote)** | `main.cpp` (`--headless`) | Lê um script `.txt` com comandos de áudio, filtros, banco de dados e presets e executa tudo em sequência. Ver [Modo headless](#-modo-headless-processamento-em-lote). |

## 🛠️ Dependências

| Ferramenta | Utilização |
| --- | --- |
| Compilador C++17, GNU Make e SQLite3 | Terminal e modo headless |
| CMake 3.16+, Ninja e Qt 6 Widgets | Compilação da interface gráfica |
| Qt 6 Multimedia | Reprodução de áudio na GUI; é opcional no CMake |
| Bash e gerenciador de pacotes (`pacman`, `apt` ou `dnf`) | Verificação e instalação assistida de dependências |

No **Windows**, os scripts utilizam **MSYS2 UCRT64** para manter compilador, Qt e SQLite3 compatíveis entre si; não é necessário instalar o Qt oficial separadamente nem configurar caminhos fixos. No **Linux**, o script reconhece Ubuntu/Debian (`apt`), Fedora (`dnf`) e Arch (`pacman`). A instalação de programas ausentes exige **internet e autorização do usuário**.

## ▶️ Como compilar e executar

### 1. Baixar e extrair o projeto no GitHub

1. Acesse o [repositório do projeto](https://github.com/INF112-Programacao2/20262-team-2), verifique se a branch **`main`** está selecionada e clique em **Code → Download ZIP**.
2. Extraia o arquivo `20262-team-2-main.zip` em uma pasta à sua escolha (por exemplo, `Downloads` ou `Área de Trabalho`).
3. Abra a pasta extraída até encontrar a raiz do projeto — ela deve conter os arquivos **`Makefile`**, **`executar-windows.cmd`**, **`executar.sh`** e a pasta **`gui/`**.
   - *Atenção:* ao extrair o ZIP no Windows, costuma ser criada uma pasta externa e outra interna com o mesmo nome (`20262-team-2-main\20262-team-2-main`). Entre na pasta interna onde está o `Makefile`. Não execute o programa diretamente de dentro do `.zip` sem extrair.

**Não é necessário instalar Git, clonar o repositório ou mover o projeto para `C:\dev`.**

---

### 2. Como abrir o terminal e entrar na pasta do projeto

Antes de rodar comandos manuais no terminal, navegue até a pasta raiz onde está o `Makefile`:

* **No Linux ou Windows com Ubuntu (WSL):**
  1. Abra o terminal do Ubuntu/Linux.
  2. No WSL, o disco `C:` do Windows fica em `/mnt/c/` e usa barras normais (`/`). Use `cd` entre aspas (necessário se o caminho tiver espaços ou parênteses, como `(2)`):
     ```bash
     cd "/mnt/c/Users/SEU_USUARIO/Downloads/20262-team-2-main/20262-team-2-main"
     ```
     > **Dica rápida:** no Explorador de Arquivos do Windows, clique na barra de endereço da pasta do projeto, digite **`wsl`** e aperte **Enter** para abrir o terminal Ubuntu já dentro dela. Se não souber o caminho exato, procure com:
     > ```bash
     > find ~ /mnt/c/Users -maxdepth 5 -name "executar.sh" 2>/dev/null
     > ```
  3. Digite `ls` para confirmar que `Makefile`, `src` e `executar.sh` estão na pasta atual.

* **No Windows (MSYS2 UCRT64):**
  1. Abra o terminal **MSYS2 UCRT64** pelo menu Iniciar.
  2. Digite `cd ` (com um espaço no final), arraste a pasta do projeto do Explorador de Arquivos para dentro do terminal e aperte **Enter** — ou digite o caminho usando `/c/`:
     ```bash
     cd "/c/Users/SEU_USUARIO/Downloads/20262-team-2-main/20262-team-2-main"
     ```

---

### 3. Opção A — Execução automática pelos scripts (recomendado)

Os scripts `executar-windows.cmd` e `executar.sh` automatizam a verificação de dependências, a compilação e a execução dos modos.

#### No Windows (`executar-windows.cmd`)

1. Dê **dois cliques em `executar-windows.cmd`** dentro da pasta extraída.
2. O inicializador verifica se o **MSYS2** está instalado. Se estiver ausente, baixa e instala automaticamente (aceite as permissões solicitadas pelo Windows).
3. O script abre o ambiente **UCRT64**, identifica os pacotes ausentes e pede autorização (`[S/n]`) antes de instalá-los.
4. No menu **Na Escuta?**, escolha a opção desejada (1 para GUI, 2 para terminal, 3 para demonstração ou 4 para headless).

> Para evitar falhas do Qt/CMake em caminhos com acentos ou espaços no Windows, o script prepara uma cópia de compilação em `%PUBLIC%\NaEscuta-Portatil\fonte` (`C:\Users\Public\NaEscuta-Portatil\fonte`) e salva os WAVs de demonstração em `resultados/` dentro dessa mesma pasta.
>
> **Se a primeira instalação do MSYS2 apresentar conflito de atualização:** abra o atalho **MSYS2 UCRT64**, execute `pacman -Syu`, conclua a atualização e reinicie o terminal se solicitado. Depois abra novamente `executar-windows.cmd`.

#### No Linux (`executar.sh`)

1. Abra o terminal na raiz do projeto e execute:
   ```bash
   bash ./executar.sh
   ```
2. O script identifica o gerenciador de pacotes (`apt`, `dnf` ou `pacman`), pede autorização para instalar somente os pacotes ausentes e abre o menu interativo. No Linux, os WAVs de demonstração são salvos em `data/saida/`.

#### Menu e atalhos diretos por linha de comando

Ao abrir `executar-windows.cmd` ou `bash ./executar.sh`, aparece o menu:

```text
1) Abrir interface grafica (Qt)
2) Abrir terminal interativo
3) Gerar WAV de demonstracao
4) Executar script headless
5) Instalar/verificar todas as dependencias
6) Diagnostico
0) Sair
```

Para pular o menu e executar uma ação diretamente pela raiz do projeto:

| Comando | Função |
| --- | --- |
| `bash ./executar.sh --gui` | Compila a GUI com CMake/Ninja e abre a interface |
| `bash ./executar.sh --cli` | Compila e abre o programa de terminal |
| `bash ./executar.sh --demo` | Compila e exporta um WAV de demonstração |
| `bash ./executar.sh --headless script.txt` | Compila e executa o script `.txt` indicado |
| `bash ./executar.sh --deps` | Verifica e instala todas as dependências (CLI + GUI) |
| `bash ./executar.sh --check` | Exibe diagnóstico de compiladores e caminhos |
| `bash ./executar.sh --build-cli` | Somente compila o terminal/headless |
| `bash ./executar.sh --build-gui` | Somente compila a interface gráfica Qt |

---

### 4. Opção B — Compilação e execução manual (todos os comandos)

Caso prefira rodar cada etapa manualmente no terminal sem usar os scripts de menu, siga os comandos abaixo conforme o seu sistema operacional.

#### 4.1. Linux (Ubuntu / Debian / WSL)

1. **Instalar as dependências** (compilador C++, `make`, SQLite3, CMake, Ninja e Qt 6):
   ```bash
   sudo apt-get update
   sudo apt-get install -y build-essential libsqlite3-dev cmake ninja-build qt6-base-dev qt6-multimedia-dev
   ```
   *(Em outras distribuições: no **Fedora**, use `sudo dnf install -y gcc-c++ make sqlite-devel cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel`; no **Arch Linux**, use `sudo pacman -S --needed base-devel sqlite cmake ninja qt6-base qt6-multimedia`.)*

2. **Compilar o executável de terminal e modo headless:**
   ```bash
   make
   ```
   *(Opcional: use `make -j2` para compilar dois arquivos simultaneamente e acelerar o processo. Ao final, é gerado o binário `./processador_audio`.)*

3. **Compilar a interface gráfica Qt 6 (opcional):**
   ```bash
   cmake -S gui -B build-gui-portatil -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build-gui-portatil --target gui --parallel 2
   ```

4. **Preparar pasta de saída e converter áudio para WAV PCM 16-bit (se necessário):**
   O programa exige arquivos `.wav` no padrão **PCM 16-bit**. Caso queira testar um arquivo salvo em 24-bit, float ou outro formato, converta-o antes com `ffmpeg`:
   ```bash
   mkdir -p data/saida
   ffmpeg -y -i data/vento.wav -c:a pcm_s16le -ar 44100 -ac 2 data/vento_16bit.wav
   ```

5. **Executar o modo desejado:**
   ```bash
   ./processador_audio                                           # 1) Terminal interativo
   ./processador_audio --headless teste_headless.txt             # 2) Modo headless (lote)
   ./processador_audio data/tipoe2_limpo.wav data/saida/demo.wav # 3) Demonstração rápida
   ./build-gui-portatil/gui                                      # 4) Interface gráfica Qt
   ```

#### 4.2. Windows (via terminal MSYS2 UCRT64)

1. **Instalar o MSYS2** (no Prompt de Comando / CMD do Windows, apenas se não estiver instalado):
   ```bat
   winget install --id MSYS2.MSYS2 --exact --source winget --accept-source-agreements --accept-package-agreements
   ```
   *(Alternativa via PowerShell, caso o `winget` não esteja disponível:)*
   ```bat
   powershell -NoProfile -Command "Invoke-WebRequest -Uri '[https://repo.msys2.org/distrib/msys2-x86_64-latest.exe](https://repo.msys2.org/distrib/msys2-x86_64-latest.exe)' -OutFile '%TEMP%\naescuta-msys2-setup.exe'"
   "%TEMP%\naescuta-msys2-setup.exe" in --confirm-command --accept-messages --root "C:\msys64"
   ```

2. **Atualizar a lista de pacotes e instalar as dependências** (dentro do terminal **MSYS2 UCRT64**):
   ```bash
   pacman -Sy --needed --noconfirm make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-multimedia
   ```

3. **Copiar os códigos-fonte para uma pasta sem espaços ou acentos** (evita erros do `moc`/CMake do Qt no Windows):
   ```bash
   mkdir -p /c/Users/Public/NaEscuta-Portatil/fonte /c/Users/Public/NaEscuta-Portatil/resultados
   tar -C . --exclude='./.git' --exclude='./build*' --exclude='./data/saida' --exclude='*.o' --exclude='*.exe' --exclude='*.sqlite3*' -cf fontes.tar .
   tar -C /c/Users/Public/NaEscuta-Portatil/fonte -xf fontes.tar
   rm -f fontes.tar
   cd /c/Users/Public/NaEscuta-Portatil/fonte
   ```

4. **Compilar o terminal/headless e a interface gráfica:**
   ```bash
   # Terminal e headless (gera processador_audio.exe)
   make -j2 CXX=/ucrt64/bin/g++ EXTRA=-pipe

   # Interface gráfica Qt 6 (opcional)
   cmake -S gui -B /c/Users/Public/NaEscuta-Portatil/build-gui-ucrt64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++ -DCMAKE_CXX_FLAGS=-pipe
   cmake --build /c/Users/Public/NaEscuta-Portatil/build-gui-ucrt64 --target gui --parallel 2
   ```

5. **Executar o modo desejado:**
   ```bash
   ./processador_audio.exe                                              # 1) Terminal interativo
   ./processador_audio.exe --headless teste_headless.txt                # 2) Modo headless (lote)
   ./processador_audio.exe data/tipoe2_limpo.wav ../resultados/demo.wav # 3) Demonstração rápida
   /c/Users/Public/NaEscuta-Portatil/build-gui-ucrt64/gui.exe           # 4) Interface gráfica Qt
   ```

> **Observações e problemas comuns:**
> - **Alvos extras do Makefile:** o comando `make` compila somente o executável de terminal/headless. Os alvos adicionais vêm de `tools/portatil.mk`: `make deps`, `make gui`, `make run-gui`, `make build-cli`, `make run-cli`, `make demo` e `make diagnostico`.
> - **Não misture ambientes no Windows:** use sempre o terminal **MSYS2 UCRT64** (nunca `MINGW64` ou Git Bash) para evitar conflitos entre compiladores e bibliotecas do Qt.
> - **Erros frequentes:** se o `make` não encontrar arquivos, confirme com `pwd` e `ls` se você está na pasta que contém o `Makefile`; se a GUI não abrir no Linux/WSL, verifique se há suporte gráfico (WSLg/X11/Wayland) ativo na sessão.

---

## 📜 Modo headless (processamento em lote)

O modo headless executa um script de texto linha a linha, sem interface gráfica. Pela execução portátil, use `bash ./executar.sh --headless script.txt`; para a compilação manual, use:

```bash
./processador_audio --headless script.txt        # Linux
./processador_audio.exe --headless script.txt    # Windows
```

Regras gerais:

- Linhas vazias e comentários iniciados com `#` são ignorados.
- Cada comando que falha imprime o número da linha e o motivo, conta como falha e **o script continua** nas linhas seguintes. Ao final é impresso um resumo, e o programa retorna código de saída diferente de zero se houve alguma falha.
- `carregar` reinicia a cadeia de filtros; `exportar` grava o arquivo e também limpa a cadeia para o próximo trecho do script.
- A exportação **não sobrescreve** um arquivo existente, a menos que o comando termine com `sobrescrever`.
- Os filtros só são aplicados no momento do `exportar`, na ordem em que foram declarados.

### Comandos de áudio e filtros

| Comando | O que faz |
| --- | --- |
| `carregar <entrada.wav>` | Carrega o WAV na memória e reinicia a cadeia de filtros. |
| `filtro <nome> [parâmetros...]` | Adiciona um filtro à cadeia (nomes e parâmetros abaixo). |
| `exportar <saida.wav> [sobrescrever]` | Aplica a cadeia em sequência e grava o resultado. |

Filtros aceitos em `filtro <nome> ...`:

| Nome | Parâmetros | Exemplo |
| --- | --- | --- |
| `volume` | `<multiplicador>` | `filtro volume 1.2` |
| `normalizador` | `[alvo] [ganho_max_db]` | `filtro normalizador 0.9 30` |
| `cortador` | `<inicio_ms> [fim_ms]` | `filtro cortador 0 2000` |
| `distorcao` | `<drive> <limite> <reducao_saida>` | `filtro distorcao 2.0 0.8 0.9` |
| `eco` | `<atraso_ms> <repeticao>` | `filtro eco 500 0.5` |
| `realce_frec` (ou `realce_freq`) | `<freq_central_hz> <ganho_db> [largura_faixa]` | `filtro realce_frec 1000 6` |
| `limpa_ruido` | `[corte_grave_hz corte_agudo_hz]` | `filtro limpa_ruido` |
| `estereo_mono` | nenhum | `filtro estereo_mono` |
| `ganho_canal` | `<ganho_esq_db> <ganho_dir_db>` | `filtro ganho_canal 3.0 -2.0` |

### Comandos de banco de dados e presets

| Comando | O que faz |
| --- | --- |
| `banco <caminho.db>` | Abre ou cria o banco SQLite; `:memory:` usa um banco temporário em RAM. |
| `cadastrar_usuario <usuario> <senha>` | Cadastra um usuário (nome e senha com 1 a 50 caracteres). |
| `login <usuario> <senha>` | Autentica o usuário e inicia a sessão no script. |
| `salvar_preset <nome>` | Salva a cadeia atual como preset do usuário autenticado. |
| `carregar_preset <nome>` | Substitui a cadeia atual pelos filtros do preset. |
| `listar_presets` | Lista no terminal os presets do usuário autenticado. |
| `excluir_preset <nome>` | Remove um preset do usuário autenticado. |

Salvar, carregar, listar e excluir presets exigem `banco` aberto e `login` feito antes.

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

Saída esperada no terminal (ilustrativa):

```text
Arquivo carregado: data/tipoe2_limpo.wav
Arquivo exportado: data/saida_headless.wav (4 filtro(s) aplicado(s))
Resumo: 4 filtro(s) aplicado(s) com sucesso, 0 falha(s).
```

### Exemplo 2: autenticação e uso de presets

```text
# Abre o banco e autentica o usuário
banco :memory:
cadastrar_usuario daniel 1234
login daniel 1234

# Monta e salva um preset
filtro limpa_ruido
filtro volume 1.3
salvar_preset voz_limpa
listar_presets

# Carrega um áudio, aplica o preset salvo e exporta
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
    class AdaptadorCortador
    class FabricaFiltros
    class GerenciadorBancoDados
    class ModoHeadless
    class InterfaceGrafica
    class ReprodutorAudio
    class VisualizacaoOnda

    DadosAudio *-- CabecalhoWav
    GerenciadorArquivoWav ..> DadosAudio : carrega/exporta
    CortadorAudio ..> DadosAudio : recorta
    FiltroAudio <|-- CadeiaFiltros
    FiltroAudio <|-- FiltroVolume
    FiltroAudio <|-- FiltroDistorcao
    FiltroAudio <|-- FiltroEco
    FiltroAudio <|-- FiltroGanhoCanal
    FiltroAudio <|-- FiltroRealceFreq
    FiltroAudio <|-- FiltroLimpaRuido
    FiltroAudio <|-- FiltroNormalizador
    FiltroAudio <|-- FiltroEstereoMono
    FiltroAudio <|-- AdaptadorCortador
    AdaptadorCortador *-- CortadorAudio : contém
    CadeiaFiltros *-- FiltroAudio : unique_ptr
    FabricaFiltros ..> FiltroAudio : cria
    ModoHeadless ..> CadeiaFiltros
    ModoHeadless ..> GerenciadorBancoDados
    InterfaceGrafica ..> CadeiaFiltros
    InterfaceGrafica ..> GerenciadorBancoDados
    InterfaceGrafica ..> ReprodutorAudio
    InterfaceGrafica ..> VisualizacaoOnda
```

**Responsabilidades:** `CabecalhoWav` guarda metadados; `DadosAudio` mantém as amostras em memória; `GerenciadorArquivoWav` lê e exporta; os filtros derivados de `FiltroAudio` processam os sinais; `CadeiaFiltros` possui e organiza os filtros; `FabricaFiltros` os cria; `GerenciadorBancoDados` persiste contas e presets; `ModoHeadless` interpreta os comandos em lote; e `InterfaceGrafica` coordena os componentes Qt. `CortadorAudio` realiza o recorte e **não** herda de `FiltroAudio`; o `AdaptadorCortador` é quem permite usá-lo na cadeia.

Para consultar **atributos, métodos, construtores, visibilidade, heranças, associações e exceções de cada classe**, veja [Diagramas de classes completos](docs/diagrama_classes_completo.md). A documentação da interface permanece em [`docs/interface-gui.md`](docs/interface-gui.md) e [`gui/README.md`](gui/README.md).

## 📚 Histórias do usuário e estado conhecido

| # | Objetivo | Situação |
| --- | --- | --- |
| 1 | Carregar e validar WAV | Implementado (chunks RIFF, somente PCM16); validar formatos inválidos no roteiro final. |
| 2 | Exportar o resultado | Implementado, com proteção contra sobrescrita; testado com o console. |
| 3 | Tratar memória com segurança | Uso de RAII/`unique_ptr`; testes de carga e sanitizadores ainda recomendados (`make debug` compila com ASan/UBSan). |
| 4 | Aplicar efeitos musicais | Volume, Distorção e Eco implementados. |
| 5 | Aplicar filtros de acessibilidade | Realce de frequência, limpeza de ruído, ganho por canal e estéreo para mono implementados. |
| 6 | Encadear filtros | Implementado no núcleo, na GUI e no headless. |
| 7 | Processamento em lote por script | Implementado em `--headless` (`modo_headless.cpp`); rodar os scripts de exemplo no ambiente de demonstração antes de apresentar. |
| 8 | Interface gráfica | Integrada à `main`; compilada e executada no Windows. |
| 9 | Contas e presets | Cadastro, login, salvamento, reinício e restauração testados no Windows (GUI); disponível também no headless. |

Os critérios de aceitação originais não foram modificados; o estado acima reflete **as verificações disponíveis**, não uma declaração de aprovação de todos os testes.

## 📁 Estrutura do repositório

```text
20262-team-2-main/
├── executar-windows.cmd       # inicializador no Windows
├── executar.sh                # menu, dependências, compilação e execução
├── Makefile                   # terminal/headless (e alvos portáteis)
├── tools/portatil.mk          # alvos extras do Makefile
├── README.md                  # este documento
├── main.cpp                   # terminal e --headless
├── include/                   # cabeçalhos WAV, filtros, banco e headless
│   └── filtros/
├── src/                       # implementações do núcleo
│   └── filtros/
├── gui/                       # Qt 6, player, visualização e CMakeLists.txt
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── README.md
├── data/                      # WAVs de exemplo; resultados em data/saida/
└── docs/                      # requisitos, contratos e diagramas de classes
    └── diagrama_classes_completo.md
```

Projeto final de **INF112 — Programação II**, Universidade Federal de Viçosa (UFV).
