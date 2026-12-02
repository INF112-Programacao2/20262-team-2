# Na Escuta? — Interface gráfica (Qt 6 Widgets)

Interface do projeto de **INF112 - Programação II**, implementada em **C++17** e **Qt 6 Widgets**.

> **Estado verificado em 02/12/2026:** a GUI foi integrada à `main` pelo Pull Request #1. A compilação e a execução no Windows foram validadas com Qt 6.12, MinGW e SQLite3. Cadastro/login, salvamento, persistência após reiniciar e restauração dos presets também foram testados manualmente. **Ainda falta validar uma compilação do zero em uma pasta extraída do ZIP e em outra máquina.**

## Recursos implementados na GUI

- Selecionar arquivo `.wav` de entrada, validar caminho e solicitar carregamento pela API `GerenciadorArquivoWav::carregar`.
- Guardar o áudio em memória com `std::unique_ptr<DadosAudio>`, sem copiar os dados de áudio.
- Exibir informações do WAV carregado: canais, taxa de amostragem, bits por amostra, quantidade de amostras e duração estimada.
- Escolher filtros e ajustar parâmetros na tela, incluindo edição de filtros que já estão na cadeia (botão ou duplo clique).
- Adicionar, remover, reordenar e limpar a cadeia; preservar a ordem visual de processamento.
- Montar `CadeiaFiltros` por meio de `ponte_filtros.cpp` e solicitar processamento com `processar`.
- Exportar pela API `GerenciadorArquivoWav::exportar`, verificando o caminho e pedindo confirmação antes de sobrescrever.
- Invalidar o resultado anterior quando a entrada ou a configuração da cadeia mudar, evitando exportar dados desatualizados.
- Exibir mensagens de estado e erros com recursos do Qt (`QMessageBox` e barra de status).
- Reproduzir áudio original e processado, com pausa, continuação, parada e barra de progresso (Qt Multimedia, quando disponível).
- Exibir as formas de onda original e processada, usando amostras de `DadosAudio` e desenho em Qt Widgets.
- Recortar um intervalo opcional com `CortadorAudio`, sem modificar o áudio original carregado.
- Processar novamente sem precisar selecionar o arquivo original outra vez.
- Apresentar a identidade visual **Na Escuta?** em preto, branco e cinza, com logo PNG transparente incorporada por recursos Qt (`.qrc`), cabeçalho fixo e área de conteúdo rolável.

### Filtros mostrados na interface

| Filtro | Integração na GUI | Observação |
| --- | --- | --- |
| Ganho de volume | Disponível | Parâmetro em dB convertido para multiplicador |
| Distorção | Disponível | Intensidade e limite; saída fixa na ponte |
| Eco / Delay | Disponível | Atraso e repetição |
| Ganho por canal | Disponível | Exige áudio estéreo |
| Reforço de frequência | Disponível | Frequência central e ganho |
| Limpeza de fala | Disponível | Cortes grave e agudo |
| Normalização de volume | Disponível | Pico-alvo (%) e ganho máximo (dB) |
| Estéreo para mono | Disponível | O arquivo mantém 2 canais com o mesmo sinal |

A ferramenta **Recortar trecho** fica na seção de processamento, fora da cadeia, porque `CortadorAudio` não implementa `FiltroAudio`. A GUI exibe a onda original com **duas alças arrastáveis** para selecionar um intervalo, sincronizadas aos campos de tempo. É possível **manter o trecho selecionado** (com o `CortadorAudio` do núcleo) ou **remover o trecho selecionado** (com uma adaptação local de `DadosAudio::substituir_amostras`, sem alterar `src/` ou `include/`). O recorte pode ser aplicado sozinho; com filtros, é executado antes da cadeia.

Os controles e chamadas das novas integrações são de responsabilidade da GUI. Os algoritmos internos pertencem ao núcleo do grupo.

## Organização de arquivos

| Arquivo | Responsabilidade |
| --- | --- |
| `main.cpp` | Iniciar `QApplication` e abrir a janela |
| `interfacegrafica.hpp` / `.cpp` | Janela Qt, botões, validações, estados e eventos |
| `catalogo_filtros.hpp` | Nomes, unidades, limites e valores padrão dos controles |
| `ponte_filtros.hpp` / `.cpp` | Adaptar os valores da tela aos construtores de filtros do núcleo |
| `CMakeLists.txt` | Configurar a compilação da GUI, Qt Multimedia opcional e ligação com o núcleo |
| `reprodutor_audio.hpp` / `.cpp` | Reprodução e parada de áudio original/processado com Qt Multimedia |
| `visualizacao_onda.hpp` | Representação gráfica de amplitude, calculada a partir das amostras |
| `identidade_visual.qrc` / `assets/logo_na_escuta.png` | Logo transparente incorporada ao executável |
| `TESTES_GUI.md` | Plano de testes manuais, critérios de aprovação e evidências |
| `TESTES_BANCO_GUI.md` | Casos de teste para autenticação e persistência de presets |
| `preset_conversao_gui.hpp` | Conversão e validação dos parâmetros armazenados nos presets |

A interface utiliza os contratos públicos de `DadosAudio`, `GerenciadorArquivoWav` e `CadeiaFiltros`, mas não implementa as regras de leitura e escrita WAV nem os algoritmos de processamento digital.

## Dependências e ferramentas

- **Qt 6 Widgets**, instalado com um compilador compatível (no Windows testado: Qt 6.12.0 / MinGW 13.1).
- **Qt 6 Multimedia** para reprodução de áudio. Se indisponível, a compilação pode ocorrer sem reprodução, conforme a configuração do CMake.
- **SQLite3 de desenvolvimento**, com `sqlite3.h` e biblioteca compatível com o compilador; a DLL também deve estar acessível em tempo de execução no Windows.
- **CMake** (mínimo indicado no `CMakeLists.txt`: 3.16) e **Ninja**.
- Compilador **C++17** e terminal para executar os comandos.

> **Importante para a apresentação:** baixar o ZIP da `main` fornece o **código-fonte**, não instala o Qt, o SQLite3, o compilador, o CMake ou o Ninja. Essas ferramentas precisam estar previamente instaladas na máquina do professor, ou o ambiente deve ser combinado com antecedência. O `Makefile` da raiz constrói o **programa de terminal**; os comandos abaixo constroem a **GUI Qt**.

### Windows — Git Bash, a partir do ZIP da `main`

1. Instale Qt 6 com **Widgets** e **Multimedia**, incluindo o kit **MinGW** correspondente, além de CMake e Ninja. No ambiente testado: Qt `6.12.0/mingw_64`, MinGW `13.1` e ferramentas em `C:/Qt/Tools/`.
2. Instale o pacote **SQLite3 para MINGW64**, compatível com o kit Qt indicado, usando o terminal do MSYS2: `pacman -S --needed mingw-w64-x86_64-sqlite3`. Esse pacote fornece `sqlite3.h`, a biblioteca de importação e a DLL. Não confunda o kit **MINGW64** com **UCRT64** ao escolher as bibliotecas.
3. Extraia o ZIP da `main` e, se necessário, **renomeie a pasta extraída para `NaEscuta`** em `C:\dev\NaEscuta` para evitar problemas com nomes de pasta que contenham caracteres especiais. Abra um Git Bash e entre **na raiz extraída** (onde estão `README.md`, `Makefile` e `gui/`).
4. Ajuste os caminhos abaixo se as versões forem diferentes e execute, na ordem:

```bash
cd /c/dev/NaEscuta

export PATH="/c/Qt/Tools/CMake_64/bin:/c/Qt/Tools/Ninja:/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.12.0/mingw_64/bin:/c/msys64/mingw64/bin:$PATH"

cmake -S gui -B build-gui -G Ninja \
  -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64 \
  -DSQLite3_INCLUDE_DIR=C:/msys64/mingw64/include \
  -DSQLite3_LIBRARY=C:/msys64/mingw64/lib/libsqlite3.dll.a

cmake --build build-gui --target gui
./build-gui/gui.exe
```

> No Windows do desenvolvimento, a GUI **só abriu corretamente quando os diretórios das DLLs do Qt, MinGW e SQLite3 estavam no `PATH`**. Por isso o comando `export PATH=...` também é necessário na execução, não apenas na compilação. Mantenha o terminal aberto ao iniciar o aplicativo.

**Resultado já testado:** a compilação terminou em `Linking CXX executable gui.exe`; a janela abriu e o cadastro/login e os presets funcionaram. **Resultado ainda pendente:** repetir os comandos acima, do zero, com um ZIP recém-extraído em um ambiente limpo. Não confunda os dois tipos de validação.

### Verificar somente a compilação da interface

O alvo `gui_verificacao` permite compilar
os arquivos da GUI separadamente, com o compilador e as bibliotecas Qt6
configurados pelo CMake:

```bash
cmake --build build-gui --target gui_verificacao -- -k 0
```

Esse alvo verifica `main.cpp`, `interfacegrafica.cpp`, `ponte_filtros.cpp` e a
geração Qt MOC. **Não compila `src/`, não vincula o programa e não executa
testes de processamento ou exportação**. Um resultado sem erros confirma
somente a compilação isolada das unidades da GUI, não o funcionamento final.

Para compilar e executar o programa completo, utilize o alvo normal **depois de configurar as dependências e o `PATH` conforme a seção Windows/Linux**:

```bash
cmake --build build-gui --target gui
./build-gui/gui.exe  # Windows (Git Bash)
# ./build-gui/gui    # Linux
```

### Linux (Ubuntu / Debian — não validado nesta versão)

```bash
sudo apt update
sudo apt install qt6-base-dev qt6-multimedia-dev libsqlite3-dev cmake ninja-build g++
cmake -S gui -B build-gui -G Ninja
cmake --build build-gui --target gui
./build-gui/gui
```

A lista de pacotes depende da versão da distribuição. **Esses comandos são uma orientação, não um teste aprovado**. Antes da apresentação em Linux, realizar uma compilação limpa e verificar também diferenças de maiúsculas/minúsculas em nomes de arquivos (`#include`).

## Como validar

Consulte [`TESTES_GUI.md`](TESTES_GUI.md) e [`TESTES_BANCO_GUI.md`](TESTES_BANCO_GUI.md). **Testes manuais concluídos em 02/12/2026, no Windows:** abertura da GUI; cadastro/login; salvamento de preset; persistência após fechar e reabrir; recuperação de filtros, ordem e parâmetros. A compilação e a execução do programa de terminal via `Makefile` também foram executadas após um ajuste local para vincular SQLite3.

**Não declarar como aprovados sem realizar:** instalação e compilação a partir de ZIP limpo, execução em outra máquina, execução Linux, todos os casos de erro, isolamento entre contas e toda a lista de testes exploratórios.

### Organização das responsabilidades

A interface está em `gui/`; processamento WAV, filtros e persistência estão em `src/` e `include/` e são mantidos pela equipe. A antiga branch `interface-qt` foi integrada à `main` pelo PR #1; alterações futuras precisam ser testadas em conjunto com o núcleo.

## Identidade visual

A interface se chama **Na Escuta?**. Seu cabeçalho fixo apresenta o logo à esquerda
e os controles usam somente preto, branco e cinza, seguindo a arte da logo.
Eles estão agrupados pela sequência de uso: entrada, reprodução,
filtros, cadeia, processamento/exportação e formas de onda. O formulário possui
rolagem vertical; a barra de status permanece visível.

A arte original está em `assets/logo_na_escuta.png` e é incorporada ao executável
por `identidade_visual.qrc` (Qt Resource System), sem depender de caminhos
externos ao distribuir o programa.

## Contas, perfis e presets SQLite (integração GUI)

- **Entrar / Cadastrar** no cabeçalho abre um formulário exclusivo de acesso. Após login ou cadastro bem-sucedido, aparece automaticamente a janela **Meus presets**. Para esta versão acadêmica, não utilize uma senha pessoal: a implementação atual do núcleo armazena as senhas em texto simples.
- Após autenticar, é possível **salvar a cadeia atual** com nome, **carregar** os filtros com parâmetros e ordem salvos e **excluir** presets. Antes de sobrescrever ou trocar a cadeia, a interface solicita confirmação.
- O banco SQLite (`na_escuta.sqlite3`) fica na pasta de dados própria da aplicação/usuário, obtida com `QStandardPaths::AppDataLocation`. Ele persiste entre execuções; não é guardado na pasta de build e não deve ser adicionado ao Git.
- O cadastro e a persistência são executados pelo **núcleo** (`GerenciadorBancoDados`), não por instruções SQL na GUI.
- A GUI representa os filtros com até **dois sliders inteiros**. Presets externos que usem parâmetros decimais, redução personalizada de Distorção, largura de Realce diferente da padrão ou valores fora do catálogo são **recusados com aviso**, para evitar alterar o processamento silenciosamente. A cadeia que já estava na tela permanece intacta.
- O recorte visual não integra a `CadeiaFiltros`: ele **não é armazenado** nos presets. Somente os filtros e seus parâmetros são salvos, conforme a API disponibilizada pelo banco.

### SQLite3 e execução em outras máquinas

O CMake utiliza `find_package(SQLite3 REQUIRED)` e vincula `SQLite::SQLite3`. Para instalar a biblioteca correta no Windows, siga o procedimento **Windows — Git Bash, a partir do ZIP da `main`**, apresentado acima. Os caminhos concretos do ambiente testado já estão incluídos naquele comando; em outra máquina, ajuste-os para a instalação local.

Se `gui.exe` compilar mas não abrir, confira se as DLLs de **Qt**, **MinGW** e **SQLite3** estão no `PATH`. Um ZIP com o código-fonte não inclui essas DLLs nem um executável pronto.

### Testes mínimos de aceitação (GUI)

1. Criar um usuário de testes, sair e autenticar novamente.
2. Montar uma cadeia com diferentes filtros, salvar um preset, fechar o aplicativo e reabri-lo.
3. Autenticar, carregar o preset e confirmar **ordem, nomes e parâmetros** na lista.
4. Processar com a cadeia restaurada; exportar o WAV resultante.
5. Editar a cadeia, tentar carregar outro preset, cancelar a confirmação e confirmar que a cadeia ficou igual.
6. Salvar um preset com nome já existente, cancelar a sobrescrita e verificar que o original permaneceu.
7. Excluir o preset e confirmar que desapareceu da lista, inclusive após reabrir a aplicação.
8. Entrar como outro usuário e confirmar que os presets da primeira conta não aparecem.
9. Confirmar que o restante da GUI (player, recorte visual, filtros, exportação) continua funcionando.

**Observação da equipe:** o programa de terminal deve vincular SQLite3 com `-lsqlite3` no `Makefile`; essa alteração já foi compilada e executada **localmente** no Windows durante a preparação da apresentação, mas precisa ser publicada e novamente validada a partir do ZIP atualizado. Rever o armazenamento de senhas antes de qualquer utilização fora da demonstração acadêmica.

### Organização visual da conta e dos presets

O cabeçalho exibe **Entrar / Cadastrar** quando desconectado e **Meus presets** após a autenticação, além de **Sair** para desconectar. O formulário de login/cadastro é independente da janela de presets. A janela **Meus presets** abre automaticamente ao autenticar e permite salvar, aplicar e excluir cadeias. A seção **04 · Cadeia de filtros** permanece dedicada à edição dos filtros. Após aplicar um preset, a janela fecha para mostrar a cadeia restaurada.
