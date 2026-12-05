# 🎧 Na Escuta? — Processador Digital de Áudio

**INF112 — Programação II · Universidade Federal de Viçosa (UFV) · 2026/2**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Interface-Qt%206%20Widgets-41CD52)
![SQLite3](https://img.shields.io/badge/Banco-SQLite3-003B57)
![WAV](https://img.shields.io/badge/%C3%81udio-WAV%20PCM16-orange)

Processador digital de áudio para **carregar, processar e exportar arquivos WAV**, com filtros de áudio encadeáveis, **interface gráfica Qt 6**, **modo headless (processamento em lote por scripts `.txt`)** e persistência de contas e presets em SQLite3. O núcleo (leitura/escrita de WAV, filtros, cadeia e banco) é compartilhado pelos três modos de uso: GUI, terminal e headless.

## 👥 Integrantes

| Nome | Matrícula | GitHub |
| --- | --- | --- |
| Arthur Saraiva Alves | 124665 | [@arthursaraivadev13](https://github.com/arthursaraivadev13) |
| Caio Guilherme Gonzaga Silvestre | 124679 | [@caioggs-quasedev](https://github.com/caioggs-quasedev) |
| Matheus Borges Nery De Mingo | 124675 | [@matheusdemingo](https://github.com/matheusdemingo) |
| Daniel Martins Teixeira | 124673 | [@DanielMT-UFV](https://github.com/DanielMT-UFV) |
| Rafael Vagner Pinto da Fonseca Souza | 124680 | [@RafaelVagner1F0](https://github.com/RafaelVagner1F0) |

## 📝 Sobre o projeto

O sistema foi idealizado para **tratamento de áudio** em duas frentes: produção musical (efeitos criativos como distorção, eco, normalização e corte) e acessibilidade auditiva que podem **realçar frequências da fala**, equilibrar os canais e atenuar ruído. Não constitui equipamento médico nem garante melhora de inteligibilidade em todos os áudios.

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
| `bash ./executar.sh --deps
