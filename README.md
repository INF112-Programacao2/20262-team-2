# 🎧 2026-2-team-2 — Processador Digital de Áudio UFV

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Formato](https://img.shields.io/badge/formato-.wav-orange)
![Status](https://img.shields.io/badge/status-em%20desenvolvimento-yellow)
![Disciplina](https://img.shields.io/badge/INF%20112-Programa%C3%A7%C3%A3o%20II-green)

Processador digital de áudio no formato **.wav**, focado em **acessibilidade auditiva** e **produção musical**. A aplicação lê o arquivo de som em binário, interpreta o cabeçalho WAV e aplica **filtros digitais** (ganho, normalizador, distorção, eco, cortador, realce de frequências, limpeza de ruído, estéreo para mono e ganho por canal) que podem ser **encadeados em sequência**, via **interface gráfica** ou **processamento em lote por scripts**.

---

## 👥 Integrantes

| Nome | Matrícula | GitHub |
|------|-----------|--------|
| Arthur Saraiva Alves | 124665 | [@arthursaraivadev13](https://github.com/arthursaraivadev13) |
| Caio Guilherme Gonzaga Silvestre | 124679 | [@caioggs-quasedev](https://github.com/caioggs-quasedev) |
| Matheus Borges Nery De Mingo | 124675 | [@matheusdemingo](https://github.com/matheusdemingo) |
| Daniel Martins Teixeira | 124673 | [@DanielMT-UFV](https://github.com/DanielMT-UFV) |
| Rafael Vagner Pinto da Fonseca Souza | 124680 | [@RafaelVagner1F0](https://github.com/RafaelVagner1F0) |

---

## Sumário

- [Integrantes](#-integrantes)
- [Sobre o projeto](#-sobre-o-projeto)
  - [Motivação](#motivação)
  - [Funcionalidades](#funcionalidades)
  - [Filtros](#-filtros)
  - [Modos de operação](#modos-de-operação)
- [Arquitetura](#arquitetura)
  - [Diagrama de classes](#diagrama-de-classes)
  - [Responsabilidades](#responsabilidades-das-classes)
- [User Stories](#-user-stories)
- [Estrutura do repositório](#-estrutura-do-repositório)
- [Tecnologias](#tecnologias)
- [Como compilar e executar](#como-compilar-e-executar)
- [Exemplo de script em lote](#-exemplo-de-script-em-lote)
- [Roadmap](#roadmap)

---

## 📝 Sobre o projeto

### Motivação

O projeto atende dois públicos:

- 🦻 **Pessoas com deficiência auditiva:** filtros que aumentam o ganho nas faixas de frequência onde há perda auditiva, equilibram canais esquerdo/direito, convertem estéreo para mono e atenuam ruídos fora da faixa da fala humana, melhorando a inteligibilidade.
- 🎶 **Produtores musicais:** filtros e efeitos criativos (distorção, eco/delay, ganho, normalizador e cortador de trechos) para tratar áudios usados em shows e outras mídias.

### Funcionalidades

- Leitura de arquivos `.wav` com **validação do cabeçalho** (marcadores `RIFF`, `WAVE`, `fmt ` e `data`).
- **Exportação** do áudio processado, com escolha de nome/caminho e opção segura de sobrescrever o original.
- **Cadeia de filtros** (`CadeiaFiltros`): a saída de um filtro é a entrada do próximo; é possível adicionar, remover e reordenar antes de executar.
- Processamento **inteiramente em RAM**, com alocação dinâmica sob medida (`std::unique_ptr`) e liberação segura da memória (inclusive em caso de exceção).
- **Interface gráfica** com controles interativos e alertas de erro amigáveis.
- **Modo headless (lote)** via scripts `.txt`, com validação de sintaxe, suporte a autenticação/presets no banco de dados e relatório de sucesso/falha por filtro.
- **Perfis e presets** de cadeias de filtros persistidos em banco de dados SQLite.

### 🔊 Filtros

| Filtro | Público | Descrição |
|--------|---------|-----------|
| Ganho de volume (`FiltroVolume`) | Geral | Amplifica ou atenua a amplitude do sinal por um multiplicador |
| Normalizador (`FiltroNormalizador`) | Geral | Ajusta o pico máximo do áudio para um nível alvo desejado |
| Cortador (`FiltroCortador`) | Geral / Produção | Mantém apenas o trecho `[inicio_ms, fim_ms)` e atualiza o cabeçalho |
| Distorção (`FiltroDistorcao`) | Produção musical | Altera a forma de onda para efeito criativo |
| Eco / Delay (`FiltroEco`) | Produção musical | Repete o sinal com atraso e atenuação |
| Realce por frequência (`FiltroRealceFreq`) | Acessibilidade | Aumenta ou atenua o ganho em faixas específicas de frequência |
| Limpeza de ruído (`FiltroLimpaRuido`) | Acessibilidade | Atenua sons fora da faixa de frequência da fala humana |
| Estéreo para Mono (`FiltroEstereoMono`) | Acessibilidade | Substitui ambos os canais pela média entre esquerdo e direito |
| Ganho por canal (`FiltroGanhoCanal`) | Acessibilidade | Aplica ganhos independentes em dB para os canais esquerdo e direito |

> Todos os filtros herdam de `FiltroAudio` e implementam o método `processar()`. Após qualquer processamento, o áudio permanece dentro das especificações do formato `.wav`.

### Modos de operação

| Modo | Descrição |
|------|-----------|
| **Interativo (GUI)** | O usuário escolhe o arquivo de entrada e o de saída, monta a cadeia de filtros, ajusta parâmetros (ganho, frequência de corte etc.), visualiza a cadeia e executa. Erros aparecem em pop-ups. |
| **Headless (lote)** | Lê um script `.txt` com comandos de banco de dados, carregamento de áudio, aplicação de filtros/presets e exportação, executa sequencialmente e informa o progresso e o status final no terminal. |

---

## Arquitetura

### Diagrama de classes

```mermaid
classDiagram
    class CabecalhoWav {
        +e_valido()
        +e_suportado()
        +configurar_formato()
    }
    class DadosAudio {
        -amostras
        +get_sample_rate()
        +get_num_canais()
        +get_bits_per_sample()
    }
    class GerenciadorArquivoWav {
        +carregar(caminho) DadosAudio
        +exportar(caminho, dados, sobrescrever)
    }
    class FiltroAudio {
        <<abstract>>
        +processar(dados)*
        +get_tipo()*
        +get_parametros()*
    }
    class FiltroX
    class CadeiaFiltros {
        +adicionar_filtro(filtro)
        +remover_filtro(indice)
        +mover_filtro(origem, destino)
        +processar(dados)
    }
    class ModoHeadless
    class InterfaceGrafica
    class GerenciadorBancoDados

    GerenciadorArquivoWav --> CabecalhoWav
    GerenciadorArquivoWav --> DadosAudio
    DadosAudio --> CabecalhoWav
    FiltroAudio <|-- FiltroX
    FiltroAudio --> DadosAudio
    CadeiaFiltros o-- FiltroAudio
    CadeiaFiltros --> DadosAudio
    ModoHeadless --> GerenciadorArquivoWav
    ModoHeadless --> CadeiaFiltros
    ModoHeadless --> GerenciadorBancoDados
    InterfaceGrafica --> GerenciadorArquivoWav
    InterfaceGrafica --> CadeiaFiltros
    InterfaceGrafica --> GerenciadorBancoDados
    GerenciadorBancoDados --> CadeiaFiltros
```

### Responsabilidades das classes

| Classe | Responsabilidade |
|--------|------------------|
| `CabecalhoWav` | Estrutura, valida e manipula os 44 bytes do cabeçalho; fornece os parâmetros do formato |
| `DadosAudio` | Guarda as amostras em RAM, garante alocação/liberação segura e expõe os metadados |
| `GerenciadorArquivoWav` | Lê e grava arquivos WAV; lança exceções específicas (`ExcecaoWav`) em caso de falha |
| `FiltroAudio` *(abstrata)* | Molde comum a todos os filtros |
| `FiltroX` *(derivadas)* | Implementam `processar()` com a manipulação específica de cada filtro |
| `CadeiaFiltros` | Fila ordenada de filtros; adicionar, remover, reordenar e executar em sequência |
| `ModoHeadless` | Interpreta scripts `.txt`, gerencia sessão/presets no banco e executa o processamento em lote |
| `InterfaceGrafica` | Renderiza a GUI, captura interações e exibe estado, cadeia e alertas |
| `GerenciadorBancoDados` | Persiste perfis e presets em SQLite e os converte em instâncias de `CadeiaFiltros` |

---

## 📚 User Stories

| # | Ator | Objetivo |
|---|------|----------|
| 1 | Usuário | Carregar `.wav` e ter o cabeçalho interpretado e validado |
| 2 | Usuário | Exportar o áudio processado em um novo arquivo |
| 3 | Usuário | Processar arquivos extensos com segurança e sem vazamentos de memória |
| 4 | Produtor musical | Aplicar filtros e efeitos para shows e mídias |
| 5 | Pessoa com deficiência auditiva | Melhorar a inteligibilidade do som |
| 6 | Usuário | Encadear filtros em sequência |
| 7 | Usuário | Processar arquivos em lote via scripts `.txt` |
| 8 | Usuário | Usar o programa por interface gráfica |
| 9 | Usuário | Salvar perfil e presets de filtros em banco de dados |

Os critérios de aceitação completos e os Cartões CRC estão em [`docs/`](docs/).

---

## 📁 Estrutura do repositório

```text
20262-team-2/
├── docs/
│   └── User Stories & Cartões CRC.pdf
├── include/
│   ├── cabecalho_WAV.hpp
│   ├── cortador_audio.hpp
│   ├── dados_audio.hpp
│   ├── excecoes_WAV.hpp
│   ├── excecoes_banco.hpp
│   ├── filtro_cortador.hpp
│   ├── gerenciador_arquivo_WAV.hpp
│   ├── gerenciador_banco_dados.hpp
│   └── filtros/
│       ├── cadeia_filtros.hpp
│       ├── fabrica_filtros.hpp
│       ├── filtro_audio.hpp
│       ├── filtro_distorcao.hpp
│       ├── filtro_eco.hpp
│       ├── filtro_estereo_mono.hpp
│       ├── filtro_ganho_canal.hpp
│       ├── filtro_limpa_ruido.hpp
│       ├── filtro_normalizador_volume.hpp
│       ├── filtro_realce_freq.hpp
│       ├── filtro_volume.hpp
│       └── funcoes_auxiliares.hpp
├── src/
│   ├── cabecalho_WAV.cpp
│   ├── cortador_audio.cpp
│   ├── dados_audio.cpp
│   ├── excecoes_WAV.cpp
│   ├── excecoes_banco.cpp
│   ├── filtro_cortador.cpp
│   ├── gerenciador_arquivo_WAV.cpp
│   ├── gerenciador_banco_dados.cpp
│   └── filtros/
├── data/                # áudios de exemplo (.wav)
├── main.cpp             # ponto de entrada (CLI / modo headless)
├── modo_headless.hpp    # interface do interpretador de scripts em lote
├── modo_headless.cpp    # implementação do modo headless
├── Makefile             # regras de compilação (g++ -std=c++17 -lsqlite3)
└── README.md
```

---

## Tecnologias

| Categoria | Ferramenta |
|-----------|------------|
| Linguagem | C++17 |
| Formato de áudio | WAV (PCM 16-bit) |
| Interface gráfica | a definir |
| Banco de dados | SQLite 3 (`libsqlite3`) |
| Build | Makefile / g++ |
| Controle de versão | Git / GitHub |

---

## Como compilar e executar

### Pré-requisitos (Linux / WSL)

```bash
sudo apt update && sudo apt install -y g++ make libsqlite3-dev
```

### Compilação e execução

```bash
# Compilar o projeto
make

# Execução padrão
./processador_audio

# Modo headless (processamento em lote via script)
./processador_audio --headless script.txt
```

---

## 📝 Exemplo de script em lote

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

## Roadmap

- [x] Leitura e validação do cabeçalho WAV
- [x] Exportação de arquivos
- [x] Filtros básicos (ganho, distorção, eco, normalizador, cortador)
- [x] Filtros de acessibilidade (realce por frequência, limpeza de ruído, estéreo para mono, ganho por canal)
- [x] Cadeia de filtros
- [x] Modo headless
- [x] Perfis e presets em banco de dados
- [ ] Interface gráfica

---

Projeto final de Programação II (INF 112) — Universidade Federal de Viçosa (UFV)