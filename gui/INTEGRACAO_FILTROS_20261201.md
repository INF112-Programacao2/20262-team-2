# Novas integrações da interface Qt — 01/12/2026

Alterações restritas a `gui/` que utilizam as classes já entregues pelos colegas na `main`.

- **Normalização de volume:** `FiltroNormalizador(alvo, ganho_max_db)`. Na tela, alvo é porcentagem (1–100% convertido para 0.01–1.0), ganho máximo em dB (0–40, padrão 30).
- **Estéreo para mono:** `FiltroEstereoMono()` não recebe parâmetros, requer WAV estéreo e **mantém dois canais iguais** no arquivo, conforme implementação do núcleo.
- **Corte de áudio:** `CortadorAudio::cortar(audio, inicio_ms, fim_ms)` não é um `FiltroAudio`. Na seção 05, a GUI permite arrastar duas alças na onda original, sincronizadas com os tempos em segundos (convertidos para ms). Há dois modos: manter a seleção via CortadorAudio, ou remover a seleção e unir as partes restantes via recorte_audio_gui.hpp; ambas as operações ocorrem antes da cadeia. É permitido processar somente o recorte, sem filtros.

## Checklist de validação no Windows

1. Após incorporar a `origin/main`, **reconfigure** o CMake: o núcleo recebeu novos arquivos `.cpp` que precisam ser incluídos no build.
2. Compile o alvo `gui` e abra `gui.exe`.
3. Em um WAV de baixo volume, adicione Normalização, ajuste 90% / 30 dB, processe, reproduza e exporte.
4. Em um WAV estéreo, adicione Estéreo para mono, processe, reproduza e exporte. Confirme que a interface mantém o arquivo estéreo, pois o núcleo copia a média para ambos os canais.
5. Em um WAV mono, confirme o aviso da GUI para Estéreo para mono.
6. Carregue um WAV, sem filtro, ative recorte, arraste cada alça e escolha **Manter seleção**. Processe e exporte; confira duração reduzida e original intacto.
7. Troque para **Remover seleção**, processe e confira que os trechos antes e depois estão unidos. Teste também uma alça no início ou no final do áudio.
8. Altere os números de início/fim e verifique que as alças acompanham; depois arraste as alças e confira os números.
9. Tente remover o áudio inteiro: a GUI deve bloquear com aviso.
10. Tente início após a duração e fim menor que o início: a GUI deve bloquear com aviso.
11. Com recorte + filtros, confirme que o recorte é aplicado primeiro; depois altere o intervalo e processe novamente.
12. Refaça as verificações de carregamento, filtros anteriores, pausa/continuação, ondas e exportação.

**Observação:** a validação real dos algoritmos é responsabilidade do núcleo. O papel da GUI é expor os parâmetros corretos, chamar as APIs e apresentar os resultados/erros.

**Não executar git add em `src/` ou `include/` para registrar esta integração.**

**Resultado da auditoria:** merge simulado entre `interface-qt` (`6825c14`) e `main` (`35151b7`) sem conflitos. As fontes do núcleo foram compiladas em Linux com C++17. A GUI Qt6 não foi compilada nesta sessão por falta das bibliotecas Qt6 no ambiente de auditoria.
