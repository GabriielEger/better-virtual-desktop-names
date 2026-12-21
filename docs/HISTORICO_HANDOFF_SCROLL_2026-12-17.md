# Publicação 3.0.11 — encaminhamento
Fonte de publicação preservado byte a byte do Developer Empty Owner Ledger
Hardening. SHA-256 1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7.
O scroll experimental está em arquivo separado e não integra a submissão.

## Log recebido em 17/12
Pasted text(1).txt tem três END com updateErrors=0,
uncleanedThreadStates=0 e abandonedThreadStates=0; seis pares
CLEANUP begin/owner restored=1, três READY, FIT label/editor e PID 43656.
O trecho começa durante cleanup e não inclui o READY inicial. O validador
estrito rejeita a sequência incompleta. Os encerramentos observados estão
limpos. A identidade do binário depende do relato de instalação.
Não é necessário repetir o probe nativo. Para completar a evidência formal,
recuperar o início do log se disponível; caso contrário registrar a limitação
no PR. O usuário reportou funcionamento correto.

## Próximas ações de publicação
1. No PR https://github.com/ramensoftware/windhawk-mods/pull/8629 atualizar
   manualmente somente mods/task-view-desktop-name-fixes.wh.cpp com o fonte
   indicado acima. Conferir Files changed. Estado remoto não consultado nesta rodada.
2. Atualizar descrição com hash, observações do log e limitação do trecho.
   Incluir URLs públicas RAW reais das capturas originais; preservar a
   ilustração identificada como assistida por IA. Ver docs/PR_DESCRIPTION_TEMPLATE.md
   no Developer. Registrar contato/retorno real do autor de Task View Customizer.
3. Aguardar CI do novo commit, solicitar /ai-review e tratar resultados.
   Registrar o risco de unload excepcional com delegates vivos e solicitar
   avaliação do mantenedor. Depois solicitar /ready-for-reviewer.
4. Aprovação e merge dependem dos mantenedores. Nenhuma escrita remota foi feita.
