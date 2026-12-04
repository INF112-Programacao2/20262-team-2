# Validação da integração do banco na interface — INF112

**Escopo:** integração da GUI com o SQLite3. `GerenciadorBancoDados`, `FabricaFiltros` e as exceções de banco pertencem ao núcleo da equipe.

**Última atualização:** 02/12/2026. **Referência:** `main`, após a integração do PR #1 (`37a917f`).

## Teste automático relatado fora do Qt

O histórico deste documento registra um programa C++17 ligado a SQLite3 que testou cadastro, autenticação, salvamento de uma cadeia com os oito tipos de filtro, listagem, recuperação, conversão para sliders, exclusão e parâmetros não representáveis. **Resultado relatado: passou no Linux.** A saída e a configuração desse teste não estão anexadas neste documento; ele não substitui a execução da GUI no Windows nem uma compilação limpa.

## Ambiente da validação manual relatada

- **Sistema:** Windows 64 bits, terminal Git Bash / MSYS2 UCRT64.
- **GUI:** Qt 6.12.0 Widgets, C++17, MinGW 13.1, CMake e Ninja.
- **Banco:** SQLite3 3.53.4, instalado via MSYS2 MINGW64, com include e biblioteca informados ao CMake.
- **Compilação:** `cmake --build /c/dev/NaEscuta-Build-Banco --target gui` terminou com `Linking CXX executable gui.exe`.
- **Execução:** janela abriu com as pastas de DLLs Qt, MinGW e SQLite3 no `PATH`.
- **Fonte da evidência:** testes manuais informados pelo integrante da GUI em 02/12/2026; logs e capturas individuais ainda precisam ser anexados para registro formal.

## Checklist manual no Windows

Marcação `[x]` = comportamento confirmado pelo integrante durante a sessão de validação; **não** significa teste automatizado nem aprovação de todas as condições de uma funcionalidade.

- [x] CMake encontrou Qt6 e SQLite3 e compilou `gui.exe` sem erro.
- [x] O aplicativo abriu na branch `main` com as DLLs necessárias disponíveis.
- [ ] Abrir na primeira execução, **sem banco preexistente**, e verificar a criação do arquivo SQLite.
- [x] Cadastro de usuário de teste e login funcionaram.
- [ ] Ao sair, a GUI impede salvar, carregar e excluir presets sem autenticação.
- [x] Salvar uma cadeia com dois filtros e seus parâmetros em um preset.
- [x] Fechar e reabrir: o preset continua disponível após login.
- [x] Carregar o preset restaura os dois filtros e seus parâmetros.
- [ ] Verificar especificamente se carregar um preset **invalida o áudio processado anteriormente**.
- [ ] Cancelar a substituição da cadeia preserva os itens existentes.
- [ ] Cancelar a sobrescrita preserva o preset antigo.
- [ ] Excluir um preset o remove da lista e ele continua ausente após reiniciar.
- [ ] Outro usuário não vê nem consegue carregar presets da primeira conta.
- [ ] Presets incompatíveis são rejeitados sem alterar a cadeia atual.
- [ ] Revalidar em roteiro único: WAV original, reprodução, editor de recorte, filtros, exportação e reabertura do arquivo final.
- [ ] Repetir a configuração, compilação e execução **num ZIP da `main` extraído em pasta limpa**, sem aproveitar arquivos de build anteriores.

## Como registrar evidências

Para cada item pendente concluído, registrar data, commit, Windows/Qt/compilador, passos, WAV e/ou conta de teste, resultado observado e evidência (terminal ou captura). Não inserir senhas reais, dados pessoais ou o arquivo `.sqlite3` no repositório.

```text
Caso:
Data / commit:
Ambiente:
Entrada e passos:
Resultado esperado:
Resultado observado:
Status: aprovado / reprovado / bloqueado
Evidência:
```

## Limitações e pendências

- O núcleo atualmente armazena senhas em texto simples: use **apenas credenciais fictícias** para a apresentação; rever segurança antes de qualquer uso real.
- Presets persistem filtros, parâmetros e ordem, mas **não** intervalos de recorte.
- A GUI usa controles inteiros e pode rejeitar presets externos cujos parâmetros não sejam representáveis fielmente; esse cenário ainda precisa de teste manual.
- **Integridade do SQLite:** conferir a exclusão de presets e os registros de filtros associados (incluindo a configuração de chaves estrangeiras), para evitar registros órfãos; isso exige revisão do núcleo.
- A execução do `.exe` no ambiente de desenvolvimento depende das DLLs do Qt, MinGW e SQLite3 estarem localizáveis. A apresentação deve fornecer instruções reproduzíveis, não presumir um executável previamente compilado.
