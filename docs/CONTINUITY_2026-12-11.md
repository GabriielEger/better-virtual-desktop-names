# Continuidade e gate de publicação — 11/12/2026

> Registro histórico da 3.0.10. Estado vigente: `../BUILD_STATUS.md` e `../START_HERE.md`.


## Identificação e origem

- Entrada integral: `TaskView_PRO_3.0.10_Handoff_Verificado.zip`.
- SHA-256 da entrada: `4315c1fe8ac37994714953852005badb5f8fef75f37e854b3cf1773f1ed52ac1`.
- 77 membros regulares não criptografados; CRC e manifesto aprovados. A árvore extraída foi comparada por SHA-256 com todos os membros antes de editar: 77/77 iguais.
- Baseline funcional relatada: 3.0.6; baseline de desenvolvimento e runtime recuperados: 3.0.10. Não existe dependência cumulativa na transferência fornecida. Não foi necessário reconstrutor externo.
- Fonte integrado SHA-256: `31ca973c0d5c329dd8b1d3ce8cb4804b079eb98a93c0b873b2a5388173784297`. Mantido byte a byte. Nenhum módulo, configuração ou código de teste alterado nesta retomada.

## Qualificação da transferência

- `verify_release.py` e `--check-zip` executados: 76 arquivos mais manifesto; 77 membros aprovados; montagem determinística igual ao fonte entregue.
- `validate_windows_record.py`: 56 NOT_RUN, zero PASS, FAIL, BLOCKED ou NA. A aceitação Windows é de continuidade, não evidência de execução.
- Execução inicial normal alcançou 12 programas GCC e 8 Clang completos. A ferramenta interrompeu a chamada durante a compilação seguinte; não se atribui êxito ao comando interrompido. Os 4 programas Clang restantes foram compilados e executados separadamente com exit code 0. Total: 24/24 programas portáveis. A rodada de sanitização completou os 12 programas C++ Clang ASan/UBSan, sem diagnósticos observados, mas foi interrompida durante os contratos Python. A suíte Python foi executada separadamente: 65/65 aprovados. Logs em `EVIDENCIAS_RETOMADA_2026-12-11.txt`; evidências integrais anteriores permanecem intactas.
- Ambiente Linux; nenhum build integrado Win32/WinRT, teste Explorer, captura de tela ou CI oficial foi executado.

## Ponto exato de retomada

Engenharia local congelada; publicação ainda não iniciada. Preservar o runtime 3.0.10 até regressão reproduzida ou achado técnico procedente. Não confundir esta revisão documental com uma nova versão executável. O processo oficial foi conferido novamente em 11/12/2026:

- https://github.com/ramensoftware/windhawk-mods/wiki/Submission-checklist — testes em Windows/Windhawk estável, boot, escala, settings e disable; arquivo único, screenshot real, CI e revisão.
- https://github.com/ramensoftware/windhawk-mods/wiki — `@github` corresponde ao submitter; autoria para mod novo, changelog para atualização; ID permanente.
- https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods — justificar conceito/implementação independente; justificativa existente no README embutido e template de PR; decisão do mantenedor.
- https://github.com/ramensoftware/windhawk/wiki/Mod-submission-review-process — IA antes de revisão humana; explicar achados não atendidos.
- https://github.com/ramensoftware/windhawk-mods/wiki/Adapting-reviews-to-the-AI-era — listagem externa elegível em 2.0 beta 1+, não aprovação oficial.

Busca pública pelo ID exato não retornou correspondência explícita; consulta direta ao catálogo indisponível nesta ferramenta. Unicidade NÃO certificada; reconsultar catálogo e PRs no momento de submeter. Nenhuma ação em GitHub foi realizada.

## Gate de publicação (ordem operacional)

| Gate | Estado | Condição de conclusão |
|---|---|---|
| P0 — baseline e pacote | APROVADO LOCAL | Fonte e manifesto íntegros, pacote reproduzível; conservar original. |
| P1 — identidade e direitos | PENDENTE | Login GitHub efetivo do submitter; confirmar nome público (Eger é somente metadado local), autoria, proveniência, créditos e direitos GPL-3.0-only. Não solicitar senha/token. |
| P2 — evidência visual | PENDENTE | Captura real 3.0.10 em Win+Tab, sanitizada, URL direta HTTPS em domínio permitido, checada em navegador. |
| P3 — compatibilidade e catálogo | PENDENTE EXTERNO | Registrar evidências Windows reais disponíveis (sem inventar PASS), confirmar ID e escopo no catálogo/PRs; cumprir exigências efetivas da publicação. Aceitação de continuidade não equivale a evidência oficial. |
| P4 — artefato de submissão | BLOQUEADO POR P1–P2 | Gerar fora do projeto com `tools/prepare_submission.py`; settings e código idênticos; validar conteúdo e SHA-256; somente um `.wh.cpp`. |
| P5 — PR/CI/revisões | NÃO INICIADO | Autorização para abrir PR; apenas arquivo único, template de autoria preservado; CI, `/ai-review`, correções justificadas, `/ready-for-reviewer`, revisão humana. |
| P6 — publicação | NÃO INICIADO | Merge e confirmação no catálogo oficial. Listagem externa não é merge. |

P1/P2 são as próximas dependências concretas. Consultar `START_HERE.md`, `docs/RELEASE.md`, `docs/PR_DESCRIPTION_TEMPLATE.md`. `TEST_PLAN.md` e `docs/WINDOWS_TEST_RECORD.csv` preservam 56 cenários de regressão. A03 mantém risco residual de chamadas síncronas e UI XAML bloqueada: não forçar teardown; defeito em cenário normal deve ser corrigido. Sem evidência de regressão, não reabrir runtime por especulação.

## Alterações nesta entrega

Somente documentação, logs e manifesto. Novo pacote integral, preservando todos os artefatos originais, sem novo número de versão executável. Para retomada posterior, abrir primeiro `START_HERE.md` e este documento; não depender da memória do chat.
