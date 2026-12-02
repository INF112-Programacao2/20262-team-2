# Validação da integração do banco na interface — INF112

**Escopo:** somente a GUI. O banco, as exceções e a fábrica permanecem sob responsabilidade dos integrantes do núcleo.

## Teste automático já executado fora do Qt

Foi executado um programa C++17 ligado a SQLite3 que fez cadastro, autenticação, salvamento de uma cadeia contendo os 8 tipos de filtro, listagem, recuperação, conversão para os sliders e exclusão. Foram testados também parâmetros não representáveis. **Esse teste passou em Linux**; não prova a compilação nem a execução da interface Qt no Windows.

## Checklist manual no Windows

- [ ] CMake encontra o Qt6 e SQLite3, compila `gui.exe` sem erros
- [ ] O aplicativo abre sem arquivos de banco preexistentes
- [ ] Cadastro de usuário e login funcionam
- [ ] Ao sair, a GUI impede salvar, carregar ou excluir presets
- [ ] Salvar uma cadeia com filtros diferentes, preservando a ordem
- [ ] Fechar/reabrir: preset continua listado após login
- [ ] Carregar preset reconstrói a cadeia e invalida o áudio processado anteriormente
- [ ] Cancelar a substituição de cadeia preserva os itens existentes
- [ ] Cancelar sobrescrita preserva o preset antigo
- [ ] Excluir um preset o remove do banco após confirmação
- [ ] Outro usuário não vê nem carrega presets da primeira conta
- [ ] Presets incompatíveis são rejeitados sem alterar a cadeia atual
- [ ] WAV original, reprodução, editor de recorte, filtros e exportação continuam funcionando

## Limitações conhecidas

O núcleo atualmente armazena senhas em texto simples: use apenas credenciais fictícias para a avaliação. O formato dos presets guarda cadeias de filtros, **não** intervalos de recorte. A GUI possui controles inteiros e recusa presets de origem externa que não possam ser representados fielmente.
