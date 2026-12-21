> **Continuidade:** estado e evidência mais recentes em START_HERE.md e docs/CONTINUIDADE_MESTRE_2026-12-17.md. Os registros abaixo preservam o estado de sua data.

# Third Review Consolidated Candidate — 3.0.11 (13/12/2026)

Base integral: Third Review Draft, commit f37d76f reportado pelo revisor. Fonte anterior `90178d3d8a9b1f7137354d7968ca1de252f327596ce7cb2b6d84fbe96ff31a3f`. Nova revisão original preservada em `AI_REVIEW_PR_8629_THIRD_ORIGINAL.md`. O status inicial NOT_RUN foi supersedido: o probe nativo do candidato atual passou em 15/12/2026; ver a seção de atualização de evidências ao final. Não confundir esse probe isolado com qualificação integrada Explorer/Windhawk.

## Disposição integral dos apontamentos

| ID | Ação | Critério / limite |
|---|---|---|
| T3-01a | Remover RetainImageForOrphan, retainedImage, bloqueio de reativação e retenção da classe | Nenhuma referência adicional à própria DLL. Registro da classe usa UNCHANGED_REFCOUNT; só módulos XAML/host têm referências próprias balanceadas. |
| T3-01b | Estado Detached/Lost: endpoint secundário independente, confirmação síncrona de retorno, limpeza na STA | Reparo de transporte com hook WH_CALLWNDPROC temporário e restrito à thread proprietária, somente após parada. Sem hook global permanente. |
| T3-01c | Thread morta: verificar handle sinalizado e contagem de testemunhas de todos os delegates, incluindo lista/IME | Estado vazio pode ser destruído; registros não vazios e sem testemunhas são abandonados sem Release fora da STA. Se testemunhas persistirem, não declarar unload seguro. |
| T3-02 | Overlap: opção 1 permanece; opção 2 preparada | Contato manual com autor, sem alegar envio ou aceite. Ver CONTACT_TASK_VIEW_CUSTOMIZER.md. |
| T3-03 | Capturas reais antes/depois como primeira evidência; arte divulgada como segunda | Capturar durante homologação final. Não inventar imagens. Exporter aceita duas URLs RAW distintas, verifica ordenação e disclosure. |
| T3-04 | ARM64: não testado (não dizer não suportado) | Metadado x86-64 preservado. |
| T3-05 | Eliminar RootSchedule, DiscoveryRetry, discoveryRetry, sessionSeen e lastSession | Sem caminho de produção removido. |
| T3-06 | Contadores/accessors de probe fora do fonte shipping, ElementEvents::State removido | Probe ainda instrumentado via macro; builder elimina bloco de instrumentação. |
| T3-07 | Remover asserts de runtime e comentários de harness, includes repetidos e comentário de amalgamação | static_assert de contrato de compilação permanecem. |
| T3-08 | StringSetting::make RAII | Sem checks redundantes de NULL; defaults e interpretação decimal preservados. |
| T3-09 | WindhawkUtils::SetFunctionHook tipado | Cinco content e três Show candidatos, assinaturas intactas, validação de aliases preservada. |
| T3-10 | Remover prefixo TVPRO dos logs de produção | Logs históricos permanecem intactos; validador novo distingue formato. |
| T3-11 | Retirar tv3 das cinco famílias de chaves | 27 defaults preservados; migrador offline, backup manual antes da instalação. |
| T3-12 | ContainerContentChanging em DesktopsList provado | Quando painel ItemsStackPanel/ItemsWrapGrid suporta o evento, suprimir LayoutUpdated fora da janela de 250 ms de materialização. Fallback explícito para templates sem suporte. Reavaliar ao Show e preservar binding diferido após early fit. |

## Lifetime e limite ainda aberto

A sugestão de prosseguir com FreeLibrary mesmo quando há testemunhas de delegates vivos de uma STA encerrada **não foi adotada**. A morte da thread não prova a destruição dos delegates; AddRef/Release/destrutor em outra thread pode acessar código já desmontado. O novo código não mantém a própria DLL por referência adicional nem sinaliza sucesso por timeout. Reduz referências fortes através de fontes fracas nos adapters de elementos, IME e lista. Inspeciona testemunhas somente após handle da thread sinalizado. Zero testemunhas é condição necessária, não prova geral de retorno de um destrutor concorrente em outra thread. Registros mortos não vazios são mantidos sem liberar COM fora da STA. Recursos de heap/handles eventualmente abandonados podem durar até o fim do processo; não equivalem a uma imagem do mod mantida pelo loader.

A barreira normal é retorno síncrono por janela privada após revogação e destruição das duas janelas. Destruição espontânea da janela principal não publica confirmação prematura; a segunda janela permite juntar o retorno da WndProc. Se ambas se perderem, o transporte de recuperação procura HWND do mesmo PID/TID, instala WH_CALLWNDPROC somente nessa thread, sem dados privados enviados à janela nativa, cria janela privada, remove o hook e usa a barreira privada. Não executar XAML no hook temporário. A recuperação exige janela alcançável, thread cooperativa e remoção bem-sucedida. Não tratar UnhookWindowsHookEx sozinho como garantia global de quiescência.

Se uma thread morta mantiver testemunhas indefinidamente, ou uma thread viva não oferecer transporte recuperável, o unload pode permanecer bloqueado; logs CLEANUP BLOCKED identificam. Também continuam possíveis falhas persistentes de revogação, classe ainda em uso e join de worker. O contrato Windhawk não fornece cancelamento de unload seguro para este caso. R1/T3-01 permanece **mitigado, com risco residual a avaliar pelo mantenedor**, não resolvido de forma universal. Não provocar morte/hang no Explorer para testar; o caso persistente é verificado por política portátil e recuperação real em processo isolado. Não aceitar use-after-unload deliberado.

## Referências

- Terceira revisão, commit f37d76f, arquivo original neste pacote.
- Taskbar Labels, padrão RunFromWindowThread: https://github.com/ramensoftware/windhawk-mods/blob/1a8361d1e61301c79853e0388137e063e767727f/mods/taskbar-labels.wh.cpp#L328
- Task View Customizer, ContainerContentChanging e cleanup: https://github.com/ramensoftware/windhawk-mods/blob/1a8361d1e61301c79853e0388137e063e767727f/mods/task-view-customizer.wh.cpp#L2375
- Microsoft UWP ListViewBase.ContainerContentChanging: https://learn.microsoft.com/en-us/uwp/api/windows.ui.xaml.controls.listviewbase.containercontentchanging
- Microsoft UnhookWindowsHookEx: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-unhookwindowshookex
- Windhawk Mod lifetime: https://github.com/ramensoftware/windhawk/wiki/Mod-lifetime
- Windhawk Global objects and process shutdown: https://github.com/ramensoftware/windhawk/wiki/Global-objects-and-process-shutdown (documents explicit `Wh_ModUninit` cleanup and owner-thread release for XAML/COM references).

## Follow-up: Third Review Scheduling Hardening Candidate

Base integral verificada: fonte `6103223eed06440327808b72dbae1b7ae9959361ecf555f811280219fa9d607d`. Fonte novo `420707df2ee049b9139ddc103868aba1f46ed45ec17368be289387c1e18e3158`. A revisão do fluxo confirmou que `listProbePending` podia ficar pendente sem manter `more`/timer quando o prazo não havia chegado, ou ser apagado incondicionalmente durante caminhada diferida ainda em cooldown. `PlanListProbe` separa Cancel/Wait/Bind, preserva trabalho até o prazo, nunca inscreve inline e cancela quando o root perde elegibilidade. As condições de fallback e a janela de materialização permanecem. Nenhuma alteração na recuperação de owner, no unload, nas configurações ou no fitting. A política de lifetime não tem solução universal comprovada neste ambiente; mantém-se o bloqueio conservador em caso de testemunhas vivas. A homologação isolada do probe nativo foi concluída em 15/12/2026 (N01–N10 + fence PASS). O runtime Windhawk integrado, as URLs públicas das imagens e o contato externo permanecem pendentes. Testar somente o candidato atual (não os anteriores). Ver evidências atuais.


## Atualização de evidências — 15/12/2026

As capturas originais Before/After foram recebidas e preservadas sem tratamento em `evidence/`. O proprietário reporta as etapas integradas T3-W01–T3-W10 concluídas; o log integral do Windhawk ainda não foi anexado, portanto os estados permanecem `USER_REPORTED_COMPLETE`, não PASS independente. A primeira tentativa do probe foi interrompida em `0xC000013A`; a execução posterior passou BUILD_PASS, N01–N10, delivery fence, oito S_OK e RUN_PASS, com log em `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`. A inspeção read-only do PR #8629 confirma que a branch ainda contém o commit `f37d76f...`, e não o candidato local. Ver `docs/WINDOWS_THIRD_REVIEW_EVIDENCE_2026-12-15.md`.


## Evidence update — native probe passed (15/12/2026)

The exact current candidate `420707...` completed the isolated native event probe on Windows 11 build 26300.0 AMD64 with MSVC 14.52.37025 / SDK 10.0.26100.0. BUILD_PASS, N01–N10, delivery fence, eight S_OK removal readbacks and RUN_PASS are recorded in `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`; all ten input hashes match. This closes the isolated native-probe gate only. It does not prove Explorer/Windhawk runtime, the integrated two-cycle unload path, or the exceptional dead-owner/live-delegate case.

Remaining external/owner gates: current full Windhawk log for two clean unload/re-enable cycles plus final same-PID activation; public RAW URLs for the two preserved original screenshots; actual contact/reply to Task View Customizer author; explicit maintainer rationale for the residual live-witness unload policy. No PR write, CI, `/ai-review` or `/ready-for-reviewer` was performed.


## Próximo gate único — atualizado em 15/12/2026

O probe nativo N01–N10 + delivery fence passou para o candidato `420707...`; não repetir sem mudança de fonte. O próximo gate é obter o log Windhawk integral da rodada atual (dois ciclos limpos de disable/re-enable e terceira ativação/SHOW/FIT no mesmo PID), validar a estrutura com `tools/verify_third_review_evidence.py`, publicar as duas capturas originais em URLs RAW verificadas e registrar o contato real com o autor de Task View Customizer. A decisão de lifetime para owner morto com delegates vivos continua sendo risco residual e precisa de racional/decisão do mantenedor. Sem ressubmissão antecipada. Source hash e evidências locais em `EVIDENCIAS_THIRD_REVIEW_CONSOLIDATED.txt` e `docs/WINDOWS_THIRD_REVIEW_EVIDENCE_2026-12-15.md`.



## Supersession — 17/12/2026
The full Windhawk log for `420707df…` has been received. It does not pass the strict gate (17 empty dead owners misclassified in the first END; second END clean). See `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md`. Current integrated source `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`; native probe inputs unchanged; focused retest pending. Earlier statements about the missing predecessor log are historical.
