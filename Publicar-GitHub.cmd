@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

set "GH_PROTO=https"
set "GH_HOST=github.com"
set "GH_OWNER=GabriielEger"
set "GH_REPO=better-virtual-desktop-names"
set "EXPECTED_REMOTE=%GH_PROTO%://%GH_HOST%/%GH_OWNER%/%GH_REPO%.git"
set "GIT_AUTHOR_NAME=GabriielEger"
set "GIT_AUTHOR_EMAIL=GabriielEger@users.noreply.github.com"

echo === Better Virtual Desktop Names - Publicar no GitHub ===

where git >nul 2>&1
if errorlevel 1 (
    echo [ERRO] git nao encontrado no PATH.
    pause
    exit /b 1
)

if not exist ".git" (
    echo [ERRO] Pasta .git nao encontrada na raiz do projeto.
    pause
    exit /b 1
)

if "%EXPECTED_REMOTE%"=="" (
    echo [ERRO] EXPECTED_REMOTE vazio.
    pause
    exit /b 1
)

git rev-parse --verify HEAD >nul 2>&1
if errorlevel 1 (
    echo [ERRO] Nenhum commit encontrado em HEAD. Faca o commit antes de publicar.
    pause
    exit /b 1
)

for /f "delims=" %%B in ('git branch --show-current 2^>nul') do set "CURRENT_BRANCH=%%B"
if /i not "%CURRENT_BRANCH%"=="main" (
    echo [ERRO] Branch atual '%CURRENT_BRANCH%' difere de 'main'.
    pause
    exit /b 1
)

set "STATUS_TMP=%TEMP%\bvdn_git_status_%RANDOM%.tmp"
git status --porcelain > "%STATUS_TMP%"
if errorlevel 1 (
    del /q "%STATUS_TMP%" 2>nul
    echo [ERRO] Falha ao executar git status --porcelain.
    pause
    exit /b 1
)
for %%A in ("%STATUS_TMP%") do set "STATUS_SIZE=%%~zA"
del /q "%STATUS_TMP%" 2>nul
if not "%STATUS_SIZE%"=="0" (
    echo [ERRO] Worktree sujo. Faca commit ou limpe as alteracoes antes de publicar:
    git status --short
    pause
    exit /b 1
)

git config user.name "%GIT_AUTHOR_NAME%"
git config user.email "%GIT_AUTHOR_EMAIL%"
git remote set-url origin "%EXPECTED_REMOTE%" >nul 2>&1
if errorlevel 1 (
    git remote add origin "%EXPECTED_REMOTE%"
    if errorlevel 1 (
        echo [ERRO] Nao foi possivel configurar o remoto origin.
        pause
        exit /b 1
    )
)

echo [1/3] Executando auditoria e verificacao local...
python tools/audit_repo.py
if errorlevel 1 (
    echo [ERRO] Auditoria falhou. Push abortado.
    pause
    exit /b 1
)
python tools/verify_release.py
if errorlevel 1 (
    echo [ERRO] verify_release.py falhou. Push abortado.
    pause
    exit /b 1
)

echo [2/3] Verificando divergencia de tags remotas...
for /f "delims=" %%T in ('git tag -l "v*"') do (
    for /f "tokens=1" %%L in ('git rev-parse "%%T^{}" 2^>nul') do (
        for /f "tokens=1" %%R in ('git ls-remote --tags origin "refs/tags/%%T^{}" 2^>nul') do (
            if /i not "%%L"=="%%R" (
                echo [ERRO] Tag remota '%%T' ja existe apontando para outro commit.
                echo        Tags publicadas sao imutaveis. Avance para a proxima versao patch.
                pause
                exit /b 1
            )
        )
    )
)

echo [3/3] Enviando branch main e tags anotadas para origin...
git push -u origin main --follow-tags
if errorlevel 1 (
    echo [ERRO] Falha no git push. Se o remoto ja possui commits anteriores, sincronize primeiro.
    pause
    exit /b 1
)

echo [OK] Repositorio publicado com sucesso em %EXPECTED_REMOTE%.
pause
exit /b 0
