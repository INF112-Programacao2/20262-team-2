@echo off
setlocal EnableExtensions
REM Na Escuta? - iniciar pelo Windows sem exigir Git Bash, CMake ou Qt preinstalados.
REM Precisa de internet para instalar dependencias ausentes.

set "MSYS_ROOT="
if defined MSYS2_ROOT if exist "%MSYS2_ROOT%\usr\bin\bash.exe" set "MSYS_ROOT=%MSYS2_ROOT%"
if not defined MSYS_ROOT if exist "C:\msys64\usr\bin\bash.exe" set "MSYS_ROOT=C:\msys64"
if not defined MSYS_ROOT if exist "%LOCALAPPDATA%\Programs\MSYS2\usr\bin\bash.exe" set "MSYS_ROOT=%LOCALAPPDATA%\Programs\MSYS2"
if not defined MSYS_ROOT if exist "%PROGRAMFILES%\MSYS2\usr\bin\bash.exe" set "MSYS_ROOT=%PROGRAMFILES%\MSYS2"

if not defined MSYS_ROOT (
    echo [Na Escuta] MSYS2 nao foi encontrado.
    where winget >nul 2>&1
    if errorlevel 1 (
        echo [Na Escuta] winget indisponivel. Baixando o instalador OFICIAL do MSYS2.
        echo Fonte: https://repo.msys2.org/distrib/msys2-x86_64-latest.exe
        set "NAESCUTA_SETUP=%TEMP%\naescuta-msys2-setup.exe"
        powershell -NoProfile -Command "Invoke-WebRequest -Uri 'https://repo.msys2.org/distrib/msys2-x86_64-latest.exe' -OutFile '%TEMP%\naescuta-msys2-setup.exe'; if ((Get-AuthenticodeSignature '%TEMP%\naescuta-msys2-setup.exe').Status -ne 'Valid') { exit 2 }"
        if errorlevel 1 (
            echo [ERRO] Falha no download/assinatura. Instale pelo site https://www.msys2.org/
            goto :erro
        )
        echo [Na Escuta] Instalando MSYS2. Autorize a solicitacao do Windows se aparecer.
        "%TEMP%\naescuta-msys2-setup.exe" in --confirm-command --accept-messages --root "%SYSTEMDRIVE%\msys64"
        if errorlevel 1 goto :erro
    ) else (
        echo [Na Escuta] Vou solicitar a instalacao do MSYS2 pelo Windows Package Manager.
        echo Pode aparecer uma solicitacao de permissao do Windows.
        winget install --id MSYS2.MSYS2 --exact --source winget --accept-source-agreements --accept-package-agreements
        if errorlevel 1 goto :erro
    )
    if exist "%SYSTEMDRIVE%\msys64\usr\bin\bash.exe" set "MSYS_ROOT=%SYSTEMDRIVE%\msys64"
    if not defined MSYS_ROOT if exist "%LOCALAPPDATA%\Programs\MSYS2\usr\bin\bash.exe" set "MSYS_ROOT=%LOCALAPPDATA%\Programs\MSYS2"
    if not defined MSYS_ROOT (
        echo [ERRO] MSYS2 instalado, mas nao localizado automaticamente.
        echo Informe a pasta com: set MSYS2_ROOT=CAMINHO_DA_INSTALACAO
        goto :erro
    )
)

REM O script Bash prepara a copia de compilacao em PUBLIC.
REM Nao use robocopy /MIR aqui: isso poderia apagar bancos e WAVs gerados.
set "MSYSTEM=UCRT64"
set "MSYS2_PATH_TYPE=minimal"
set "CHERE_INVOKING=1"
pushd "%~dp0"
if errorlevel 1 goto :erro
"%MSYS_ROOT%\usr\bin\bash.exe" -lc "bash ./executar.sh"
set "RESULTADO=%ERRORLEVEL%"
popd
echo.
echo [Na Escuta] Saidas de audio e compilacoes: %PUBLIC%\NaEscuta-Portatil
if not "%RESULTADO%"=="0" (
    echo [ERRO] O programa terminou com codigo %RESULTADO%.
    goto :erro
)
echo Pressione qualquer tecla para fechar.
pause >nul
exit /b 0

:erro
echo.
echo Consulte as mensagens acima. Pressione qualquer tecla para fechar.
pause >nul
exit /b 1
