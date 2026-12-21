# Liberação pré-submissão — 3.0.11 — 2026-12-11

> **Estado vigente — primeira revisão IA:** consulte [registro de ações](AI_REVIEW_PR_8629.md). As instruções anteriores de manter a arte no README, de código congelado e de revisão pronta estão superadas. A entrega atual é intermediária: documentação de overlap atualizada, arte removida localmente, runtime ainda inalterado. Não enviar novo commit nem solicitar revisão humana até resolver os gates.

## Decisão do proprietário (registro de continuidade)
O proprietário confirmou expressamente em 11/12/2026: autor público Gabriel Eger; conta GitHub GabriielEger; autoria, proveniência, créditos e direitos de distribuição sob GPL-3.0-only; declaração de assistência do ChatGPT. P1 concluído por declaração, não por certificação jurídica independente. Submissão manual, sem conexão/escrita no GitHub. Este documento prevalece sobre os estados pendentes de P1 nos registros históricos.

## Estado atual
- P0: manifesto e montagem verificados; runtime/configurações preservados.
- P1: confirmado pelo proprietário.
- P2: imagem comercial AI-styled mantida; captura real da 3.0.11 ainda não recebida. Não confundir com evidência técnica.
- P3: ID definitivo `task-view-desktop-name-fixes` escolhido pelo proprietário em 11/12/2026, que informou ter investigado e não encontrado conflitos. Disponibilidade registrada por declaração do proprietário, não verificação independente. Windows: 56 cenários NOT_RUN; nenhuma compilação Windows ou CI efetuada localmente; CI remoto inicial registrado em CI_PR_8629.md.
- P4: fonte canônico consolidado; enviado ao PR em rascunho. Correção local de duas anotações de DLL pronta para novo commit. Sem alteração funcional.
- P5: PR #8629 em rascunho; CI inicial com dois erros de identificação e um item manual AMD64. Correção local pronta; novo CI/revisão IA pendentes. P6: publicação não realizada. Ver [CI do PR #8629](CI_PR_8629.md).

## Ação do proprietário — somente evidências externas
1. Em sessão normal do Windows 11 x64, versão estável do Windhawk, demais mods desativados, compilar/instalar a 3.0.11; registrar build (winver), versão Windhawk e ambiente. Usar perfil Adaptive e três nomes neutros, por exemplo `Work`, `Engineering Projects and Technical Documentation`, `Research, Automation and Software Development`. Capturar Win+Tab antes/depois com mesma escala, nomes e disposição; no mínimo a captura real com mod ativo. Não usar tratamento generativo nem expor dados pessoais. Hospedar no repositório público de imagens como `task-view-3.0.11-before.png` e `task-view-3.0.11-after.png`, ou enviar ao assistente para inspeção. Testar URL raw em janela anônima. Não enviar imagens no PR.
2. Verificar funcionamento após restart do Explorer/reboot; escala 125%/150%, múltiplos monitores quando disponíveis; alterar configurações, renomear, desativar/reativar e conferir restauração. Registrar resultados efetivos em cópia de docs/WINDOWS_TEST_RECORD.csv; usar TEST_PLAN.md como plano de referência. Sem resultado, manter NOT_RUN; não alegar homologação total.
3. ID confirmado pelo proprietário sem conflitos encontrados; se necessário, reconferir catálogo https://windhawk.net/mods, arquivo https://github.com/ramensoftware/windhawk-mods/blob/main/mods/task-view-desktop-name-fixes.wh.cpp e busca de PRs https://github.com/ramensoftware/windhawk-mods/pulls?q=is%3Apr+%22task-view-desktop-name-fixes%22 (todos os estados). Não alterar o ID sem decisão do proprietário.
4. Retornar URLs reais, build Windows, versão Windhawk, resultados efetivos. Atualizar `src/Header.inc` com a captura real como imagem principal, preservando a arte ilustrativa; reconstruir e gerar as duas edições sincronizadas conforme RELEASE.md. O CLI exporta somente cópia idêntica. Verificar equivalência byte a byte da seção settings/runtime. Não usar URL fictícia.

## Política de entrega (decisão posterior do proprietário)
Somente Edição Developer e Edição Usuário, completas e atualizadas. Fonte integrado único, identidade e arte oficial incorporadas à fonte modular; nenhum `.wh.cpp` avulso ou documento PR avulso é entregue. Rascunho do PR em `docs/PR_DESCRIPTION_TEMPLATE.md` (Developer).

## Procedimento manual GitHub após liberação
- Sincronizar fork GabriielEger/windhawk-mods com upstream main sem descartar alterações próprias. Criar branch dedicada `add-better-virtual-desktop-names` a partir da main sincronizada (já criada pelo proprietário).
- Adicionar exclusivamente `mods/task-view-desktop-name-fixes.wh.cpp` na branch; commit `Add Better Virtual Desktop Names mod`.
- Comparar base `ramensoftware/windhawk-mods:main` com head `GabriielEger/windhawk-mods:add-better-virtual-desktop-names`; conferir Files changed: 1 arquivo novo. Título `Add Better Virtual Desktop Names`. Manter template oficial e autoria com assistência de IA / ChatGPT marcados; preencher evidências reais. Não incluir ZIP, imagens ou arquivos de desenvolvimento.
- Após abrir PR, corrigir CI e comentar `/ai-review`. Responder achados, atualizar mesma branch e repetir. Depois de CI aprovado e revisão IA tratada, comentar `/ready-for-reviewer`. Encerrar após merge e conferência do catálogo; não confundir PR com aprovação.

Referências oficiais consultadas nesta etapa: https://github.com/ramensoftware/windhawk-mods/wiki/Submission-checklist (edição 05/12/2026), https://github.com/ramensoftware/windhawk/wiki/Mod-submission-review-process, https://github.com/ramensoftware/windhawk-mods/blob/main/.github/pull_request_template.md.

## Alteração de ID pré-publicação
Em 11/12/2026 o proprietário substituiu `task-view-desktop-name-fix-pro` por `task-view-desktop-name-fixes`. Nome comercial, versão, autoria e runtime preservados. Instalações locais com o ID antigo são distintas para o Windhawk; não há migração automática de configurações. Desativar o mod antigo antes de testar o novo e replicar ajustes personalizados, se houver. Nenhuma alteração remota.
