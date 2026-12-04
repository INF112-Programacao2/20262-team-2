#!/usr/bin/env bash
# Na Escuta? -- inicializador portatil para Linux e MSYS2 UCRT64.
set -Eeuo pipefail

ORIGEM="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
ROOT="$ORIGEM"

log() { printf '\n[Na Escuta] %s\n' "$*"; }
erro() { printf '\n[ERRO] %s\n' "$*" >&2; exit 1; }
comando() { command -v "$1" >/dev/null 2>&1; }

[[ -f "$ROOT/Makefile" && -f "$ROOT/gui/CMakeLists.txt" && -d "$ROOT/src" ]] || \
  erro "A pasta deste script nao contem Makefile, gui/CMakeLists.txt e src/. Copie os arquivos para a raiz do ZIP extraido."

if [[ "${MSYSTEM:-}" == UCRT64 ]]; then
  PLATAFORMA=windows
elif [[ "$(uname -s)" == Linux ]]; then
  PLATAFORMA=linux
elif [[ -n "${MSYSTEM:-}" ]]; then
  erro "Abra o terminal MSYS2 UCRT64 (MSYSTEM=UCRT64); atual: ${MSYSTEM}. Nao misture MINGW64 com UCRT64."
else
  erro "Ambiente nao suportado. Use MSYS2 UCRT64 no Windows ou Linux Bash."
fi

# A variavel MSYSTEM, isoladamente, nao prova que estamos em um MSYS2 real.
# Git Bash ou shells configurados manualmente podem anunciar UCRT64 sem pacman.
# Priorize os binarios da MESMA instalacao MSYS2, evitando g++ do Qt oficial.
if [[ "$PLATAFORMA" == windows ]]; then
  if [[ ! -x /usr/bin/pacman.exe && ! -x /usr/bin/pacman ]]; then
    erro "MSYSTEM=UCRT64, mas pacman nao existe em /usr/bin. Este shell nao e um MSYS2 completo. Abra 'executar-windows.cmd' pelo Explorador (ele localiza/instala o MSYS2) ou abra o atalho oficial 'MSYS2 UCRT64'. Nao use o shell que encontra g++ em C:/Qt/Tools."
  fi
  export PATH="/ucrt64/bin:/usr/bin:$PATH"
  comando pacman || erro "Pacman existe, mas nao esta acessivel. Confira a instalacao MSYS2."
fi

# O Windows tem um defeito conhecido de automoc/moc em paths com Unicode.
# O .cmd prepara uma copia em PUBLIC; aqui damos a mesma protecao para MSYS2 direto.
if [[ "$PLATAFORMA" == windows ]]; then
  comando cygpath || erro "cygpath nao encontrado. Use o shell MSYS2 UCRT64."
  PUBLIC_DIR="${PUBLIC:-${SYSTEMDRIVE:-C:}\\Users\\Public}"
  WORKSPACE="$(cygpath -u "$PUBLIC_DIR")/NaEscuta-Portatil"
  [[ -n "$WORKSPACE" && "$WORKSPACE" != / ]] || erro "Pasta de trabalho Windows invalida."
  mkdir -p "$WORKSPACE"
  if [[ "${NAESCUTA_STAGED:-0}" != 1 ]]; then
    STAGING="$WORKSPACE/fonte"
    if [[ "$ROOT" != "$STAGING" ]]; then
      log "Preparando copia de compilacao: $(cygpath -m "$STAGING")"
      # Copia as fontes, mas NUNCA limpa completamente STAGING: o banco SQLite
      # e arquivos de usuario podem ter sido criados pelo executavel nessa pasta.
      mkdir -p "$STAGING"
      ARQUIVO_TAR="$WORKSPACE/.naescuta-fontes-$$.tar"
      MANIFESTO_NOVO="$WORKSPACE/.naescuta-fontes-novo-$$.txt"
      MANIFESTO_ANTERIOR="$WORKSPACE/.naescuta-fontes-atual.txt"
      tar -C "$ROOT" --exclude='./.git' --exclude='./build' --exclude='./build-gui' \
        --exclude='./build-debug' --exclude='./build-gui-portatil' \
        --exclude='./data/saida' --exclude='*.o' --exclude='*.exe' \
        --exclude='*.db' --exclude='*.db-shm' --exclude='*.db-wal' \
        --exclude='*.sqlite' --exclude='*.sqlite3' \
        --exclude='*.sqlite3-wal' --exclude='*.sqlite3-shm' \
        --exclude='*.naescuta-backup' \
        -cf "$ARQUIVO_TAR" .
      tar -tf "$ARQUIVO_TAR" | sed 's@^\./@@' > "$MANIFESTO_NOVO"
      if [[ -f "$MANIFESTO_ANTERIOR" ]]; then
        while IFS= read -r arquivo_antigo; do
          # Apaga SOMENTE fontes previamente sincronizadas, se removidas da
          # origem. Nunca apaga arquivos desconhecidos, contas ou saidas.
          [[ -n "$arquivo_antigo" && "$arquivo_antigo" != */ && "$arquivo_antigo" != *..* ]] || continue
          if ! grep -Fxq -- "$arquivo_antigo" "$MANIFESTO_NOVO"; then
            rm -f -- "$STAGING/$arquivo_antigo"
          fi
        done < "$MANIFESTO_ANTERIOR"
      fi
      tar -C "$STAGING" -xf "$ARQUIVO_TAR"
      mv -f -- "$MANIFESTO_NOVO" "$MANIFESTO_ANTERIOR"
      rm -f -- "$ARQUIVO_TAR"
      log "Fontes sincronizadas sem apagar bancos e WAVs de usuario."
      exec env NAESCUTA_STAGED=1 NAESCUTA_ORIGEM="$ROOT" \
        bash "$STAGING/executar.sh" "$@"
    fi
  fi
  ROOT="$(cd "$WORKSPACE/fonte" && pwd -P)"
  RESULTADOS="$WORKSPACE/resultados"
  BUILD_GUI="$WORKSPACE/build-gui-ucrt64"
  TEMP_DIR="$WORKSPACE/temp"
  mkdir -p "$RESULTADOS" "$TEMP_DIR"
  export TMP="$(cygpath -m "$TEMP_DIR")"
  export TEMP="$TMP" TMPDIR="$TMP"
else
  RESULTADOS="$ROOT/data/saida"
  BUILD_GUI="$ROOT/build-gui-portatil"
  mkdir -p "$RESULTADOS"
fi

if [[ "$PLATAFORMA" == windows ]]; then
  PREFIXO=mingw-w64-ucrt-x86_64-
  PACOTES_CLI=(make "${PREFIXO}gcc" "${PREFIXO}sqlite3")
  PACOTES_GUI=("${PREFIXO}cmake" "${PREFIXO}ninja" "${PREFIXO}qt6-base" "${PREFIXO}qt6-multimedia")
else
  if comando apt-get && comando dpkg-query; then
    GESTOR=apt
    PACOTES_CLI=(build-essential libsqlite3-dev)
    PACOTES_GUI=(cmake ninja-build qt6-base-dev qt6-multimedia-dev)
  elif comando dnf && comando rpm; then
    GESTOR=dnf
    PACOTES_CLI=(gcc-c++ make sqlite-devel)
    PACOTES_GUI=(cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel)
  elif comando pacman; then
    GESTOR=pacman
    PACOTES_CLI=(base-devel sqlite)
    PACOTES_GUI=(cmake ninja qt6-base qt6-multimedia)
  else
    erro "Gerenciador de pacotes nao identificado. Suportados: apt (Debian/Ubuntu), dnf (Fedora), pacman (Arch)."
  fi
fi

pacote_presente() {
  local p="$1"
  if [[ "$PLATAFORMA" == windows || "${GESTOR:-}" == pacman ]]; then
    pacman -Q "$p" >/dev/null 2>&1
  elif [[ "${GESTOR:-}" == apt ]]; then
    [[ "$(dpkg-query -W -f='${Status}' "$p" 2>/dev/null || true)" == "install ok installed" ]]
  else
    rpm -q "$p" >/dev/null 2>&1
  fi
}

instalar_dependencias() {
  local modo="$1" faltam=() p
  local todos=("${PACOTES_CLI[@]}")
  if [[ "$modo" == gui || "$modo" == tudo ]]; then todos+=("${PACOTES_GUI[@]}"); fi
  for p in "${todos[@]}"; do
    if ! pacote_presente "$p"; then faltam+=("$p"); fi
  done
  if ((${#faltam[@]}==0)); then
    log "Dependencias ja instaladas. Nada a instalar."
  else
    log "Pacotes ausentes (${#faltam[@]}): ${faltam[*]}"
    printf 'Autoriza instalar somente esses pacotes? [S/n] '
    local resposta
    if [[ -r /dev/tty ]] && read -r resposta </dev/tty; then
      :
    else
      read -r resposta || erro "Sem terminal interativo para autorizar instalacao."
    fi
    case "${resposta:-s}" in [SsYy]*) ;; *) erro "Instalacao cancelada.";; esac
    if [[ "$PLATAFORMA" == windows ]]; then
      pacman -S --needed --noconfirm "${faltam[@]}" || \
        erro "pacman falhou. Em uma instalacao MSYS2 nova, execute 'pacman -Syu', reinicie o UCRT64 e tente novamente."
    elif [[ "$GESTOR" == apt ]]; then
      local sudo_cmd=()
      if ((EUID!=0)); then comando sudo || erro "sudo nao encontrado"; sudo_cmd=(sudo); fi
      "${sudo_cmd[@]}" apt-get update && "${sudo_cmd[@]}" apt-get install -y "${faltam[@]}" || erro "Falha ao instalar pacotes apt."
    elif [[ "$GESTOR" == dnf ]]; then
      local sudo_cmd=()
      if ((EUID!=0)); then comando sudo || erro "sudo nao encontrado"; sudo_cmd=(sudo); fi
      "${sudo_cmd[@]}" dnf install -y "${faltam[@]}" || erro "Falha ao instalar pacotes dnf."
    else
      local sudo_cmd=()
      if ((EUID!=0)); then comando sudo || erro "sudo nao encontrado"; sudo_cmd=(sudo); fi
      "${sudo_cmd[@]}" pacman -S --needed "${faltam[@]}" || erro "Falha ao instalar pacotes pacman."
    fi
  fi
  comando g++ || erro "g++ nao disponivel apos a instalacao."
  comando make || erro "make nao disponivel apos a instalacao."
  if [[ "$modo" == gui || "$modo" == tudo ]]; then
    comando cmake || erro "cmake nao encontrado."
    comando ninja || erro "ninja nao encontrado."
  fi
}

check() {
  log "Sistema: $PLATAFORMA; origem: $ORIGEM; fontes: $ROOT"
  for c in g++ make cmake ninja pacman; do
    if comando "$c"; then printf '  OK   %-7s %s\n' "$c" "$(command -v "$c")";
    else printf '  FALTA %s\n' "$c"; fi
  done
  printf '  Resultados: %s\n' "$RESULTADOS"
  printf '  GUI build: %s\n' "$BUILD_GUI"
  if [[ "$PLATAFORMA" == windows ]]; then
    printf '  MSYSTEM: %s\n' "${MSYSTEM:-nao definido}"
    printf '  Compilador esperado: /ucrt64/bin/g++\n'
    printf '  Pacman esperado: /usr/bin/pacman\n'
  fi
}

compilar_cli() {
  instalar_dependencias cli
  log "Compilando terminal e headless..."
  local opts=(-C "$ROOT" -j2)
  if [[ "$PLATAFORMA" == windows ]]; then
    # Evita binario de toolchain diferente no PATH.
    opts+=(CXX="$(command -v g++)" EXTRA=-pipe)
  fi
  make "${opts[@]}" || erro "Falha na compilacao do programa de terminal. Verifique os erros C++ acima."
}

arquivo_cli() {
  if [[ -x "$ROOT/processador_audio.exe" ]]; then printf '%s' "$ROOT/processador_audio.exe"
  elif [[ -x "$ROOT/processador_audio" ]]; then printf '%s' "$ROOT/processador_audio"
  else erro "Executavel do terminal nao encontrado apos make."; fi
}

compilar_gui() {
  instalar_dependencias gui
  log "Configurando e compilando GUI Qt6..."
  local opts=(-S "$ROOT/gui" -B "$BUILD_GUI" -G Ninja -DCMAKE_BUILD_TYPE=Release)
  if [[ "$PLATAFORMA" == windows ]]; then
    opts+=(-DCMAKE_PREFIX_PATH="$(cygpath -m /ucrt64)" -DCMAKE_CXX_COMPILER="$(cygpath -m "$(command -v g++)")" -DCMAKE_CXX_FLAGS=-pipe)
  fi
  cmake "${opts[@]}" || erro "Configuracao Qt/CMake falhou. Veja a causa acima."
  cmake --build "$BUILD_GUI" --target gui --parallel 2 || \
    erro "Compilacao Qt falhou. Se aparecer QtAudio no Ubuntu 24.04, aplique a compatibilidade indicada no pacote."
}

arquivo_gui() {
  if [[ -x "$BUILD_GUI/gui.exe" ]]; then printf '%s' "$BUILD_GUI/gui.exe"
  elif [[ -x "$BUILD_GUI/gui" ]]; then printf '%s' "$BUILD_GUI/gui"
  else erro "Executavel gui nao encontrado apos CMake."; fi
}

executar_cli() {
  compilar_cli
  log "Iniciando programa de terminal..."
  (cd "$ROOT" && "$(arquivo_cli)")
}

executar_demo() {
  compilar_cli
  local wav="$ROOT/data/tipoe2_limpo.wav" saida
  [[ -f "$wav" ]] || wav="$ROOT/data/teste.wav"
  [[ -f "$wav" ]] || erro "Nao encontrei WAV de demonstracao em data/."
  saida="$RESULTADOS/demo_$(date +%Y%m%d_%H%M%S)_$$_${RANDOM}.wav"
  log "Processando demo..."
  if [[ "$PLATAFORMA" == windows ]]; then
    (cd "$ROOT" && "$(arquivo_cli)" "$(cygpath -m "$wav")" "$(cygpath -m "$saida")") || erro "Demo falhou."
  else
    (cd "$ROOT" && "$(arquivo_cli)" "$wav" "$saida") || erro "Demo falhou."
  fi
  [[ -s "$saida" ]] || erro "Executou sem produzir WAV de saida: $saida"
  log "WAV criado com sucesso: $saida"
}

executar_gui() {
  compilar_gui
  log "Abrindo interface grafica..."
  (cd "$ROOT" && "$(arquivo_gui)")
}

executar_headless() {
  local script="$1"
  [[ -f "$script" ]] || [[ -f "$ROOT/$script" ]] || erro "Arquivo de comandos nao encontrado: $script"
  if [[ ! -f "$script" ]]; then script="$ROOT/$script"; fi
  compilar_cli
  log "Iniciando headless com script: $script"
  (cd "$ROOT" && "$(arquivo_cli)" --headless "$script")
}

menu() {
  while true; do
    printf '\n========== NA ESCUTA? ==========\n'
    printf '1) Abrir interface grafica (Qt)\n2) Abrir terminal interativo\n3) Gerar WAV de demonstracao\n4) Executar script headless\n5) Instalar/verificar todas as dependencias\n6) Diagnostico\n0) Sair\nOpcao: '
    local n arquivo
    read -r n || break
    case "$n" in
      1) executar_gui;;
      2) executar_cli;;
      3) executar_demo;;
      4) printf 'Caminho do script .txt (relativo a pasta do projeto): '; read -r arquivo; executar_headless "$arquivo";;
      5) instalar_dependencias tudo;;
      6) check;;
      0) return 0;;
      *) printf 'Opcao invalida.\n';;
    esac
  done
}

case "${1:-menu}" in
  menu) menu;;
  --check) check;;
  --deps) instalar_dependencias tudo;;
  --build-cli) compilar_cli;;
  --cli) executar_cli;;
  --demo) executar_demo;;
  --build-gui) compilar_gui;;
  --gui) executar_gui;;
  --headless) [[ $# -ge 2 ]] || erro "Uso: bash executar.sh --headless arquivo.txt"; executar_headless "$2";;
  *) erro "Opcao desconhecida. Use --check, --deps, --build-cli, --cli, --demo, --build-gui, --gui ou --headless ARQUIVO.";;
esac
