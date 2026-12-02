# Na Escuta? — Interface gráfica (Qt 6 Widgets)

Interface do projeto de **INF112 - Programação II**, implementada em **C++17** e **Qt 6 Widgets**.

> **Integração de perfis e presets (02/12/2026):** os controles da GUI utilizam `GerenciadorBancoDados` e `FabricaFiltros` da `main` (`ce05e7e`). O código requer SQLite3 na compilação. A execução da janela Qt no Windows ainda deve ser validada pelo responsável antes do commit.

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
| Normalização de volume | **Nova integração** | Pico-alvo (%) e ganho máximo (dB) |
| Estéreo para mono | **Nova integração** | O arquivo mantém 2 canais com o mesmo sinal |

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

A interface utiliza os contratos públicos de `DadosAudio`, `GerenciadorArquivoWav` e `CadeiaFiltros`, mas não implementa as regras de leitura e escrita WAV nem os algoritmos de processamento digital.

## Ferramentas

- Qt 6 com módulo **Widgets** (compilador compatível com a mesma instalação do Qt).
- Qt **Multimedia** para ouvir os áudios na própria aplicação. O projeto permite compilar sem esse módulo, mas a reprodução fica indisponível nesse caso.
- CMake 3.16 ou superior.
- Ninja.
- Compilador com suporte a C++17.

### Windows (Git Bash, a partir da raiz do repositório)

Ajuste as versões conforme a sua instalação; os caminhos abaixo correspondem ao ambiente utilizado no desenvolvimento:

```bash
export PATH="/c/Qt/Tools/CMake_64/bin:/c/Qt/Tools/Ninja:/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.12.0/mingw_64/bin:$PATH"

cmake -S gui -B build-gui -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build build-gui
./build-gui/gui.exe
```

No Windows usado no desenvolvimento, o alvo `gui` compilou com sucesso e o executável abriu. Se houver erro em uma nova versão do núcleo, ele ainda poderá impedir a geração de `gui.exe`.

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

Para compilar e testar o programa completo, utilize o alvo normal:

```bash
cmake --build build-gui --target gui
./build-gui/gui.exe
```

### Linux (Ubuntu / Debian)

```bash
sudo apt install qt6-base-dev cmake ninja-build g++
cmake -S gui -B build-gui -G Ninja
cmake --build build-gui
./build-gui/gui
```

Os comandos de Linux são orientações de configuração e **não representam um teste bem-sucedido desta versão**.

## Como validar

O roteiro de casos de teste está em [`TESTES_GUI.md`](TESTES_GUI.md). Registre os resultados reais, principalmente em carregamento, aplicação de cada filtro, reprodução, formas de onda, estados da interface e exportação/reabertura de WAV. Os testes exploratórios relatados durante o desenvolvimento não substituem o preenchimento de resultados e evidências no roteiro.

### Escopo da branch

A branch `interface-qt` e responsavel apenas pelos arquivos da interface. Problemas encontrados no núcleo devem ser comunicados a quem mantem `src/` e `include/`, sem alterações nesses diretorios.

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

### Dependência adicional para compilar no Windows

É necessário disponibilizar **SQLite3 de desenvolvimento** (arquivo `sqlite3.h` e biblioteca para o mesmo compilador MinGW do Qt) além de Qt6, CMake e Ninja. O CMake usa `find_package(SQLite3 REQUIRED)` e vincula `SQLite::SQLite3` ao núcleo. Dependendo da distribuição, a DLL de SQLite também precisará estar acessível ao executar `gui.exe`.

Se o CMake não localizar a dependência automaticamente, informe os caminhos concretos:

```bash
cmake -S gui -B /c/dev/NaEscuta-Build-Banco -G Ninja \
  -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64 \
  -DSQLite3_INCLUDE_DIR=C:/caminho/compativel/include \
  -DSQLite3_LIBRARY=C:/caminho/compativel/lib/libsqlite3.a \
  -DCMAKE_SUPPRESS_REGENERATION=ON
cmake --build /c/dev/NaEscuta-Build-Banco --target gui
```

**Atenção:** esses dois caminhos de SQLite são ilustrativos. Use os caminhos reais de uma instalação compatível; não cole o exemplo sem ajustá-los. Uma biblioteca de Visual Studio não é intercambiável com a biblioteca esperada por MinGW.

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

**Pendência da equipe (fora da GUI):** atualizar o build do console (`Makefile`) para compilar/vincular SQLite3; revisar o armazenamento de senhas caso o projeto seja utilizado além da demonstração acadêmica.

### Organização visual da biblioteca (patch 30)

O cabeçalho agora exibe **Entrar / Cadastrar** quando desconectado e **Meus presets** após a autenticação, além de **Sair** para desconectar. O formulário de login/cadastro é independente da janela de presets. A janela **Meus presets** abre automaticamente ao autenticar e permite salvar, aplicar e excluir cadeias. A seção **04 · Cadeia de filtros** permanece dedicada à edição dos filtros. Após aplicar um preset, a janela fecha para mostrar a cadeia restaurada. O banco e o processamento não foram alterados. (Patch 31.)
