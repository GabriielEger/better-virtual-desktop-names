# Continuidade mestre — atualização vigente 18/12/2026 (SCROLL-01 integrado para PR #8629)

Por decisão explícita do proprietário em 18/12/2026, a feature **SCROLL-01** (`experimental.ScrollAnywhere`, OFF por padrão) foi implementada e integrada para entrega neste mesmo PR #8629, preservando a baseline R4 anterior (`228a7052...`) intacta em ZIP separado.
- **Fonte integrado vigente:** SHA-256 `19e88ead98d418e25ab76a8e1e83a84fe643a1693ad26ce5e3660c2e34b6b366`.
- **Implementação:** `src/ScrollPolicy.hpp` + `src/ScrollRuntime.inc` + `experimental.ScrollAnywhere: false` (28ª chave; 27 chaves legadas e 6 perfis preservados) + integração em `Runtime.inc`, `OwnerEndpoint.inc`, `Lifecycle.inc`, `ProcessShutdownAudit.inc`, `Header.inc` e `build.py`. Zero hooks globais de mouse ou entrada sintética; revogação na STA com `CallbackWitness<1>` contabilizada em `DeadOwnerWitnesses`.
- **Validação concluída:** compilação real do `.wh.cpp` com Windhawk `clang++ 20.1.3` x64 C++23 (`0` erros, `0` warnings — `SCROLL-X01`), **18/18 C++23 PASS**, **132 testes Python PASS** (`SCROLL-P01..P14`), 4/4 módulos preservados e 10/10 entradas do probe histórico intactos.
- **Pendências reais:** qualificação no Windows 11 Win+Tab (`SCROLL-W01..W22`, `SCROLL-X02..X05` em `docs/SCROLL_ACCEPTANCE_RECORD.csv`), CI remoto do Windhawk, confirmação das URLs RAW das 2 capturas originais e revisão humana (R4-01 `DEAD_TIMEOUT`, R4-02 overlap e o novo delegate opt-in `PointerWheelChanged`). Ver `docs/SCROLL_IMPLEMENTATION_2026-12-18.md`.

---

# Continuidade anterior — estado 17/12/2026 (Fourth Review Closeout)

Fonte integrado SHA-256 `228a7052c538fd41846e07c5a3c13170ddb3661c9e5944d67a0a1c3ab3dab079`. Referência remota informada: commit 926fdaf da PR #8629. A revisão posterior está preservada em AI_REVIEW_PR_8629_FOURTH_ORIGINAL.md, com respostas, riscos e status em FOURTH_REVIEW_RESOLUTION.md. Handoff manual e comandos em SUBMISSION_HANDOFF.md. Esta seção prevalece sobre o snapshot histórico integral abaixo; preservar os IDs e a documentação técnica associada.

- R4-01/T3-01e: 1 s por owner morto sinalizado, não por owner vivo; após prazo, abandono com contagem real e risco de DLL descarregada explicitamente registrado. Não é unload seguro comprovado. Não mascarar `CLEANUP DEAD_TIMEOUT` ou abandonedThreadStates. Gate humano pendente.
- R4-02/T3-02: explicação preservada; contato ao autor não confirmado; oferecer contribuição e anexar link real caso enviado. Nenhuma ação remota foi tomada.
- R4-03/T3-03: README bilíngue e PR já usam paths públicos propostos para os originais. Verificar upload e URLs; não dizer que estão publicadas. Originais e desenho ilustrativo preservados.
- R4-04: gerador organiza includes e remove guards no single-file, mantendo módulo editável e probe intactos.
- 16/16 GCC programas, 127/127 Python, mock ASan/UBSan sem LSan e probe histórico revalidado estruturalmente com 10/10 hashes. Teste Windows novo e CI remoto não executados. Log predecessor integral rejeitado; recorte exclusivamente analítico da linha 16 (primeiro READY) ao fim passa o analisador com PID 43656, dois ciclos e três READY; arquivo original intocado. Não atribuir log ao candidato novo.
- Adotar apenas o candidato atual e os passos de publicação em SUBMISSION_HANDOFF.md; não adicionar scroll, perfis, settings ou novo escopo sem pedido. Após a nova AI review, avaliação humana; publicação depende de decisão real do mantenedor. Não reiniciar toda a matriz Windows já aceita pelo usuário; reteste focalizado recomendado por alteração de lifecycle.

---

# Snapshot anterior — Continuidade Integral (histórico, antes de R4)


## Autoridade e objetivo

Ponto de entrada único START_HERE.md. Este documento é o índice do estado conhecido e das decisões. Arquivos históricos preservam linguagem e status da época. Atualizar este arquivo, testes e manifesto ao terminar cada ciclo. Não presumir que um PR mudou por ter sido sugerido no chat. Este pacote foi preparado a partir dos arquivos disponíveis em 17/12/2026, sem acesso atual confirmado ao PR.

Objetivo atual do usuário: concluir a publicação do mod já desenvolvido. Ele prefere fazer manualmente as ações no GitHub sem conectar a conta. Depois de muitas revisões, pretende chamar revisor humano após a próxima revisão IA, desde que não haja apontamento crítico novo. Não repetir gates ou pedir campanhas completas sem alteração relevante. A homologação Windows foi aceita para continuidade pelo usuário; manter a distinção entre isso e evidências verificadas.

## Identidade e integridade

Projeto Better Virtual Desktop Names, mod ID task-view-desktop-name-fixes, autor Gabriel Eger, GPL-3.0-only, processo explorer.exe, arquitetura declarada x86-64, ARM64 não testado. Versão de trabalho 3.0.11. Fonte editável em src/ e experimental/; build.py gera task-view-desktop-name-fixes.wh.cpp.
Fonte integrado SHA-256 1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7. O ZIP Developer anterior SHA-256 9f3f4c71d4eabc999024990694284703cf709ca3b89d7ba2682a44bbf9806770. ZIP Usuario anterior SHA-256 76f5cd4756db0ca8e8b855bfc0a1af26bf18df6b661b4556b88f310fa0896640. Eles são versões integrais; nenhuma reconstrução cumulativa é necessária. Este pacote altera apenas documentação, evidência, protótipo e manifesto. A publicação deve usar o fonte integrado, não o ZIP Developer inteiro.

## Evidências atuais e significado

- Probe nativo em evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt: BUILD_PASS, N01–N10, fence, oito S_OK e RUN_PASS para entradas idênticas às atuais. Executável SHA 0eb8249f9ab92b710b9d2adfd1c5b519f31abe26170ada423cdd311977868770. Probe isolado não prova runtime no Explorer.
- Log anterior do predecessor 420707 em evidence/WINDHAWK_RUNTIME_420707df_2026-12-17.txt. Primeiro END com 17 estados vazios contabilizados como uncleaned, segundo END limpo. Análise e correção em docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md. Atribuição a erro de classificação decorre da leitura do código e dos registros, não de inspeção direta do heap.
- Log mais recente em evidence/WINDHAWK_RUNTIME_FOCUSED_2026-12-17.txt SHA-256 8852ba43faf6661f25481f1e9b08b28ff965992fdadd371d6ebce53d5fbd0eeb. 4.667 linhas, PID 43656, 3 END zerados, 6 pares CLEANUP com restored=1, 3 READY e FIT label/editor. O trecho inicia no cleanup antes do primeiro READY. Pelas linhas e sequência, o primeiro END pertence à sessão precedente; os dois ciclos completos seguintes e a terceira ativação são observáveis. Vínculo binário-fonte depende do relato do proprietário, pois o log não contém hash do binário.
- O validador combinado, executado sobre o arquivo integral, retornou REVIEW REQUIRED por END inicial sem READY. Não alterar o log para simular PASS. Verificar manualmente os ciclos subsequentes e registrar como evidência parcial. Não pedir ao usuário repetir automaticamente o teste se o objetivo é prosseguir com a homologação aceita. Restauração visual, segurança universal e autenticidade do log não são demonstradas pelos contadores.
- Resultados portáveis anteriores: 16 programas GCC e 124 testes Python. Dois testes focados ASan/UBSan passaram com detect_leaks=0; execução inicial LeakSanitizer falhou por limitação do ambiente. Clang indisponível na rodada. Evidências em evidence/PORTABLE_REGRESSION_2026-12-17.txt e PYTHON_REGRESSION_2026-12-17.txt. Não apresentá-los como novos testes Windows.
- Duas imagens reais recebidas, originais em evidence/TaskView_Before_original.webp e TaskView_After_original.webp, sem redimensionamento. URLs RAW públicas e sua inclusão no PR não confirmadas. Ilustração selecionada pelo proprietário é secundária e deve ser identificada como assistida por IA.

## Roadmap de publicação

PR https://github.com/ramensoftware/windhawk-mods/pull/8629. Última inspeção documental de 15/12 apontou Draft, commit f37d76f e fonte anterior. Posteriormente o usuário solicitou nome/descrição de commit, descrição de PR e comentários para AI e humano. O chat não confirma que os tenha enviado. Tentativa pública de consulta nesta rodada falhou. Estado atual, fonte remoto, CI, reviews, comentários e URLs são NÃO VERIFICADOS.

1. Conferir de modo somente leitura o PR atual e commit efetivo, CI, discussão e eventual AI review. Respeitar opção do usuário por execução manual. Comparar bytes do arquivo remoto com fonte local e preservar evidência do hash. Se não houver acesso, pedir link/resultado ou texto relevante, não presumir falha.
2. Um arquivo mod no PR. Se o arquivo remoto ainda estiver desatualizado, orientar substituição pelo fonte local. A descrição pode partir de docs/PR_DESCRIPTION_TEMPLATE.md, mas esse template antecede o último log e exige atualização conforme esta seção. Preservar template obrigatório do repositório. A descrição sugerida na conversa deve ser conferida antes de uso. As referências de autoria devem refletir a realidade e não inventar contato externo.
3. Confirmar CI do commit efetivo, registrar resultado e obter /ai-review se ainda não houver. Analisar conteúdo da revisão efetiva. Após avaliação, chamar revisor humano conforme desejo do usuário se não houver problema crítico novo, sem inventar exigência de revisão infinita. Risco residual e limitações devem ser apresentados de forma transparente.
4. Sobreposição com Task View Customizer e imagens são decisões de mantenedor. Contato com autor não foi comprovado. O rascunho em docs/CONTACT_TASK_VIEW_CUSTOMIZER.md nunca equivale a contato. Originais devem ser disponibilizados por URLs RAW verificadas se solicitado.
5. Nunca declarar merge, aprovação, publicação, CI ou contato sem evidência. Comandos de revisão são enviados manualmente pelo proprietário.

## Risco residual e decisões técnicas

A referência adicional à própria DLL foi removida. Desinscrição de delegates é feita na STA proprietária, com transportes privados e recuperação limitada. Um owner morto com witnesses vivos, owner vivo inacessível ou revogação persistente pode manter o descarregamento aguardando. Não forçar morte de thread ou aceitar unload deliberadamente inseguro para obter PASS. Revisão T3-01 permanece mitigada com trade-off para discussão com mantenedor. Ver docs/THIRD_REVIEW_RESOLUTION.md e original em docs/AI_REVIEW_PR_8629_THIRD_ORIGINAL.md. T3-02 overlap e T3-03 imagens seguem decisão externa. T3-04 ARM64 é não testado. Demais IDs e decisões no documento de revisão e docs/TRACEABILITY.md.

## Scroll experimental — necessidade corrigida

O usuário quer rolar horizontalmente a faixa de desktops usando a roda na área de prévias ou espaço vazio do Win+Tab, mantendo hover existente e scroll nativo na faixa. Ele esclareceu que não precisa funcionar durante arraste. Solicitou opção nas configurações, experimental e sem prejudicar publicação. Implementação não foi concluída. Em experimental/scroll_prototype estão NativeScroll.hpp, ScrollPolicy.hpp, test.cpp e README. Política numérica passou em GCC; adaptador não compilado em Windows, não registrado no root e sem revogação integrada. Nenhuma configuração foi adicionada. O pacote não oferece feature funcional. Continuar em cópia/ramo experimental após ou paralelamente à publicação, sem alterar o candidato submetido. Critérios: root TaskViewTimeline comprovado, lista DesktopsList e ScrollViewer corretos, handler de roda restrito a Task View e fora da lista/editor, respeitar eventos já tratados, hover e scroll nativo, limites, monitores, limpeza e revogação na STA. Testar compilação Windhawk e funcionamento Windows antes de oferecer para instalação. Não assegurar compatibilidade até testar. Se integrar no código publicado, novo hash, CI e validação serão necessários.

## Mapa e continuidade

- build.py e src/: construção determinística, política e runtime.
- experimental/: componentes reutilizados e probe nativo; scroll_prototype é separado.
- tests/: políticas portáveis, mocks, contratos e verificadores. tools/verify_release.py verifica inventário SHA-256, build e ZIP; tests/run_tests.py aceita --compiler g++.
- TEST_PLAN.md e docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md: matriz, com itens desatualizados superados pela evidência aqui.
- docs/SUBMISSION_HANDOFF.md, PR_DESCRIPTION_TEMPLATE.md, PR_REVIEW_RESPONSE.md: rascunhos históricos a atualizar para estado remoto.
- docs/AI_REVIEW_PR_8629_*_ORIGINAL.md: textos de revisão originais; não confundir sugestões da IA com decisões obrigatórias.
- CHANGELOG.md, BUILD_STATUS.md, EVIDENCIAS_*.txt, docs/TRACEABILITY.md: histórico preservado.
- README.md e README.pt-BR.md: guias do produto; configurações em src/Settings.yaml e docs/SETTINGS_REFERENCE.pt-BR.md.

## Segurança de dados e validação da entrega

O novo log completo é preservado para continuidade e pode conter dados operacionais como identificadores de processos, horários e comportamento. Revisar antes de publicar. Antes de qualquer ação remota, identificar conta, branch e estado efetivos. Hash SHA-256 verifica integridade comparativa e não autenticidade. Os arquivos históricos podem conter afirmações já superadas; seguir a precedência acima.

Próxima ação: conferir PR/commit/AI review por evidência atual, e orientar o proprietário ao encaminhamento humano conforme resultado. Em paralelo, desenvolver scroll apenas quando for solicitado ou não atrasar publicação.
