# R4 — teste focalizado deste candidato (não repetição da matriz integral)

Fonte SHA-256 `228a7052c538fd41846e07c5a3c13170ddb3661c9e5944d67a0a1c3ab3dab079`. Este módulo de teste prevalece sobre os estados históricos abaixo. Windows aceito pelo usuário para continuidade, não como teste executado desta revisão.

| ID | Procedimento | Critério | Status |
|---|---|---|---|
| R4-W01 | Compilar no Windhawk x64 e abrir Win+Tab após READY | Compilação OK, label/editor com ajuste; renomear nome longo, seleção e IME preservados | NOT_RUN novo fonte |
| R4-W02 | Em sessão segura, salvar trabalho, limpar log antes de habilitar; abrir/fechar e desabilitar, reabilitar com mesmo PID; repetir durante edição; terceira ativação | Dois END com zero updateErrors/uncleaned/abandoned; callbacks revogados; terceira abertura ajustada; sem crash/hang. DEAD_TIMEOUT ou BLOCKED exige análise, não PASS | NOT_RUN novo fonte |
| R4-W03 | Conferir URLs RAW das imagens em navegação anônima, bytes das originais | Antes/depois distintos, ambos visíveis; ilustração secundária identificada | PENDING upload |
| R4-CI | Commit efetivamente enviado passa CI | Registrar link e SHA CI | PENDING externo |
| R4-H | Avaliação do trade-off lifetime e overlap | Decisão real de mantenedor registrada | PENDING externo |

Não provocar propositalmente a morte de owners nem reter artificialmente delegates no Explorer. Os cenários excepcionais são cobertos por mocks, que não provam segurança de DLL/COM. `python tools/verify_third_review_evidence.py --probe "<log do probe>" --runtime "<log novo completo>"` valida estrutura com pin do candidato R4; timeout não passa. O probe já aprovado não precisa ser repetido sem alteração de seus dez inputs. As evidências anteriores permanecem históricas. 

---

> **Continuidade:** estado e evidência mais recentes em START_HERE.md e docs/CONTINUIDADE_MESTRE_2026-12-17.md. Os registros abaixo preservam o estado de sua data.

# Plano de homologação Windows — 3.0.11

**Candidato vigente:** Empty Owner Ledger Hardening `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7` — reteste focalizado; preserve a homologação funcional reportada do predecessor. Salvar trabalho, preferir sessão/VM descartável, não forçar morte de thread. Backup/migração antes da instalação (`docs/SETTINGS_MIGRATION.md`).

## Gate final T3

| ID | Execução | Aceite | Status |
|---|---|---|---|
| T3-N | Executar QUALIFICAR_XAML_WINDOWS.cmd | BUILD_PASS, N01–N10, delivery fence, 8 HRESULT S_OK, RUN_PASS e 10 hashes corretos | PASS — 15/12/2026; log `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`; executável SHA-256 `0eb8249f...` |
| T3-W01 | Compilar/ativar o fonte novo, registrar Windows, Windhawk, arquitetura, DPI e monitores; logs desde READY | Sem erros; xaml=5 host=3 na build conhecida, outra capacidade requer análise | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W02 | Win+Tab repetido, sem mover mouse, após 8 s, fechamento/abertura, após restart e hot attach | Sem transição visual Windows→mod perceptível; ambos label/editor ajustados | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W03 | Criar/excluir desktops cedo/tarde, renomear/colar texto longo, editar nomes já existentes | Sem dependência de hover, sem atraso ou regressão de fitting e limite 50→256 quando default | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W04 | Digitação, acentos/IME, caret, seleção, undo, cancelamento, commit e persistência nativa | Sem perda indevida de texto; limite segue regra nativa | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W05 | Verificar seis perfis e 27 configurações; defaults e restauração das preferências migradas, alteração open/closed | Valores e comportamento preservados; salvar/reabrir | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W06 | Fitting curto/longo, fonte/linha, tooltip, escala/monitores e outras funções Explorer/Alt+Tab/Snap | Sem interferência, clipping indevido ou regressão visual | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W07 | Com logs desde READY, abrir Win+Tab, fechar e desativar; reativar no mesmo PID e abrir novamente | CLEANUP callbacks=revoked restored=1 para owners vivos; CLEANUP EMPTY_DEAD somente com witnesses=0 abandoned=0 restored=1; END com 0 errors/uncleaned/abandoned | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W08 | Ainda no mesmo PID, editar nome, desativar durante edição; reativar e abrir Win+Tab | Segundo END limpo e terceiro READY/SHOW/FIT; sem perda de texto, hang ou restart | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W09 | Interrupção natural da inicialização, sem forçar bloqueio; teste separado após salvar log principal | Sem READY tardio, sem falha de unload | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W10 | Observar descoberta da lista e desempenho em hover/animações; criação/exclusão e troca de template | ROOT_LIST quando painel suportado; não exigir em template incompatível; manter descoberta via fallback; avaliar fluidez; criar/renomear após abertura e intervalo de cooldown, verificar que inscrição diferida não depende de hover ou novo evento de layout | USER_REPORTED_COMPLETE — predecessor; reteste apenas de regressão relacionada |
| T3-W11 | Capturar Before/After real (mesmos nomes e ambiente, mod off/on) | Sem tratamento visual, nomes fictícios; URLs RAW distintas; arte existente como segunda comparação | RECEBIDAS e preservadas byte a byte — URLs RAW públicas pendentes; dimensões 752×271 / 753×257 |

Se possível, qualificar também Windhawk estável e outra build Windows 11 em ambiente disponível; registrar NOT_RUN se indisponível. ARM64 não testado. Não extrapolar CI para runtime. Não há teste de falha forçada no Explorer. Se CLEANUP BLOCKED/DEAD ou abandono ocorrer, parar a homologação, salvar evidência e relatar. A falha persistente não é sucesso. Não tentar desbloquear forçando a thread.

**Histórico de evidências 15/12/2026 (supersedido em 17/12):** o proprietário declarou concluídas as etapas manuais T3-W01–T3-W10; como o log integral do Windhawk não foi anexado, os estados continuam `USER_REPORTED_COMPLETE`, não PASS independentemente verificado. As duas capturas originais foram recebidas e preservadas em `evidence/`; hashes/dimensões constam em `docs/WINDOWS_THIRD_REVIEW_EVIDENCE_2026-12-15.md`. A primeira tentativa do probe foi interrompida (`0xC000013A`) e permanece preservada como histórico. A execução posterior passou: 10/10 hashes, BUILD_PASS, N01–N10, delivery fence, oito HRESULT S_OK e RUN_PASS; log `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`. Não repetir o probe nem a matriz funcional sem alteração de fonte ou motivo técnico. O probe é isolado e não substitui o log Windhawk. Próximo gate: fornecer log Windhawk integral com dois ciclos completos e terceira ativação no mesmo PID, mais URLs RAW das capturas e registro de contato/lifetime.

**Logs completos:** limpar/capturar antes da primeira ativação, preservar os dois ciclos e terceira ativação no mesmo PID. A partir deste candidato o prefixo TVPRO foi removido e o END usa `abandonedThreadStates`. `python tools/verify_third_review_evidence.py --probe "probe.txt" --runtime "windhawk.txt"` verifica a estrutura, não prova autenticidade ou cobertura visual. Enviar os logs completos e os resultados reais da tabela; incluir captura original e link de eventual contato com o autor. Sem `/ai-review` até consolidar as evidências.

## Histórico anterior — não representa homologação do fonte atual

## E — First Frame Diagnosis Candidate — owner functional round complete
See `docs/WINDOWS_FINAL_OWNER_2026-12-13.md` for the latest eight PASS and scope limitations; earlier evidence remains in WINDOWS_FIRST_FRAME_OWNER_2026-12-13.md. The following table is a regression reference, not a demand to repeat the completed round.
Test in disposable VM/session first; save work and back up mod. Record exact new source SHA-256, Windows build, Windhawk version, scale/monitors, full TVPRO log. Stop on crash or hang. Do not intentionally hang Explorer to test cleanup.

| ID | Test and required result |
|---|---|
| E01 | Compile x64 in Windhawk; no build error. |
| E02 | Enable after Explorer startup and restart Explorer; READY, first open correctly fitted. |
| E03 | Reopen Win+Tab repeatedly, including after 8 seconds; no visible native-to-mod flash. |
| E04 | Create and delete desktops early/late; no delayed style transition. |
| E05 | Type/paste long names; adjust in first valid layout without visible delayed transition, limit preserved. |
| E06 | Hide/reopen and change names, scale/monitor where possible; no stale fit/flash. |
| E07 | IME composition, caret, selection, undo and cancel; no lost input. |
| E08 | Switch all six profiles/settings while open and closed; no residual stale style. |
| E09 | Tooltip, width, wrap, short and long names; no regression. |
| E10 | Alt+Tab, Snap, taskbar; repeated show/close, no interference. |
| E11 | Disable while open, closed, editing long name; repeat enable/disable; CLEANUP callbacks=revoked, restored result recorded, END and no BLOCKED/hang/crash. |
| E12 | Disable during startup when feasible; no late READY. |

Updated isolated probe N01–N07 PASS; eight final integrated scenarios PASS by owner. No additional logs or exact per-subcase detail. Remaining coverage: stable Windhawk, ARM64, failure-path analysis and original screenshot. Do not intentionally hang Explorer or repeat approved scenarios without cause.

## Histórico anterior (não descreve o candidato atual)


> **Execução simplificada do gate N01–N07:** duplo clique em `QUALIFICAR_XAML_WINDOWS.cmd` na edição Developer; o runner procura ferramentas já instaladas e imprime o caminho do log, inclusive em NOT_RUN/FAIL. Não equivale ao gate T03; ambos permanecem pendentes.


> **Gate vigente:** T03 segue com 10 NOT_RUN e fonte idêntico. N01–N07 são testes adicionais do adapter isolado, não da versão instalada. [Execução do probe](experimental/README.md); não confundir com a homologação Explorer. Nenhum cenário nativo aprovado nesta etapa.

> **Registro T03:** copie `docs/WINDOWS_T03_RECORD.csv` para fora do pacote, preencha resultados reais e `source_sha256=<hash>` em settings; execute `python tools/validate_windows_record.py "registro.csv" --transition03`. Ver [registro vigente](docs/RUNTIME_TRANSITION_03.md). Nenhum reteste adicional exigido para esta entrega, pois o fonte T03 é idêntico.


> **Gate vigente Transition 03:** teste o candidato atual, que incorpora T01/T02, sem necessidade de testar os intermediários separadamente. Consulte [cenários focados](docs/RUNTIME_TRANSITION_03.md). Os sete PASS anteriores referem-se à baseline pré-transições; não transferir.


**Status do projeto:** a aceitação histórica permite continuidade, mas a descoberta alterada e o novo contrato de unload exigem gate Windows antes de habilitar callbacks persistentes e publicar. Esta sessão não executou novos testes Windows nem inventa registros PASS. A matriz abaixo fica preservada como roteiro de regressão para quando o usuário conferir a versão e reportar algum problema. Em uma nova rodada, registrar build (`winver`), Windhawk, arquitetura, settings, DPI, monitores, logs, resultado e evidência visual sanitizada. Testes de falha apenas em VM.

## G0 — Preparação
- [ ] Backup do fonte e settings 3.0.6; desabilitar versões/probes anteriores; confirmar layout nativo; instalar o fonte integrado 3.0.11 e compilar no Windhawk estável, caso seja necessária uma reprodução futura. Registrar saída real do compilador, incluindo warnings de linker; distinguir avisos clangd.
- [ ] Matriz: Windows 11 estável atual x64, build informado do usuário 26300.10251 (confirmar arquitetura), clean sem outros mods, Styler oficial ativo sem regras concorrentes, dois monitores com DPI iguais/diferentes, 100/125/150/200%, claro/escuro/alto contraste. Não afirmar ARM64 suportado.

## G1 — Bootstrap, resolução e coexistência (A01–02, A21–23, A25, A31)
- [ ] Após instalação, observar `WAITING`, `INFRASTRUCTURE`, `CAPABILITY`, `READY`, registrar tempo; abrir Win+Tab imediatamente e depois de READY. Sem necessidade de abrir antes de ativar.
- [ ] Reiniciar Explorer com mod habilitado e repetir; reboot completo com login novo, repetir três vezes. Testar instâncias Explorer de pastas separadas; nenhum tratamento fora do shell PID.
- [ ] Cache frio em VM nova e quente após reativação/recompilação; comparar tempo de resolução e popup. Não apagar DLLs nem headers. Simular falta de rede/servidor símbolos em VM; fail-closed, sem bloquear UI, documentar tempo de desativação durante resolução.
- [ ] Confirmar root/name e host disponíveis e alvos label/editor descobertos; aliases/ABI funcionais em cada build. READY sem FIT não é aprovação. Sem popup de conflito XAML Diagnostics. Manter Styler ativo e verificar suas demais regras.
- [ ] Alt+Tab repetido, Win+Tab repetido, idle por 30 min. Medir latência e CPU antes/depois, contagens FIT/VERIFY; sem escrita/reflow repetitiva. Testar 1, 10, 30+ desktops; registrar p95/p99 quando possível.

## G2 — Restauração, concorrência (A03, A18–20, A26, A40)
- [ ] Desabilitar/reabilitar 20 vezes com Task View aberto/fechado; recompilar com editor aberto; verificar retorno visual, tamanho de fonte, margem, MaxLength, tooltip e coluna nativos. `END uncleanedThreadStates=0 disposedThreadStates=N`, sem CLEANUP incompleto.
- [ ] Alterar settings rapidamente, inclusive em repouso; última configuração deve vencer sem polling visível. Abrir/fechar/recriar hosts e monitores; contagem de threads e memória não cresce sem limite. Validar shutdown/restart com atividade de UI.
- [ ] Em VM, usar cenário UI ocupada e resolução de símbolos em progresso durante desativação. Não forçar encerramento de threads; medir demora; se houver espera sem progresso ou propriedade residual, registrar falha P0 (não marcar aprovada).
- [ ] Testar bindings, tooltip nativo, estilos de terceiro e regras propositadamente concorrentes (em VM); não sobrescrever terceiro nem apagar binding. Remover regras de teste após comparação.

## G3 — Fit e 27 parâmetros (A05–16, A24, A28–29, A39)
Usar nomes curtos, nomes ligeiramente maiores, palavras estreitas/largas, Unicode e sequências longas. Testar alongar e encurtar o mesmo nome. Comparar FIT previsto/VERIFY real e screenshot sem hover/com hover. Qualquer ajuste completo previsto mas realmente truncado reprova. Fonte normal=0 preserva tamanho real; retorno após contingência obrigatório.

| Parâmetro | Cenário verificável | Aprovação |
|---|---|---|
| Perfil | 6 presets, Custom; mesmos nomes | Ordem e etapas previstas em docs/SETTINGS_REFERENCE.pt-BR.md |
| Personalizar limites | Alternar em preset | Só valores personalizados quando ativo |
| Expandir largura | Custom on/off | Diferença esperada, sem crescimento do cartão |
| Largura útil | 25/50/100% em Custom | Limites estáveis |
| Preservar margem esquerda | on/off | Original no on, custom no off |
| Margem esquerda | 0/4/24 DIP | Efeito apenas sem preservar |
| Folga | 0/2/16 | Respeita botão |
| Reserva mínima | 16/32/80 | Sem sobreposição do X |
| Medir botão | on/off | Orçamento coerente com hover e não hover |
| Largura explícita | on/off | Miniatura e cartão invariáveis |
| Fonte normal | 0/8/12/32 | Nativa ou override viável; Somente largura ignora override; sem clipping vertical |
| Shrink linha única | Custom on/off | Apenas quando encaixa completo |
| Redução linha única | 0/10/40% | Maior fonte legível dentro dos limites |
| Wrap | Custom on/off | Retorna à fonte normal ao quebrar |
| Wrap+shrink | Custom on/off e Wrap off | Sem redução inútil, comportamento documentado |
| Redução com quebra | 0/15/40% | Só se texto completo couber |
| Fonte mínima | 6/11/32 | Não aumenta fonte menor |
| Passo | 0,25/0.25/2 | Discreto, maior candidato viável |
| Máximo linhas | 1/2/3 | Respeita linha nativa, sem expansão externa |
| Altura linha | 100/115/160% | Sem recorte ou sobreposição |
| Altura máxima | 0/28/96 | Limita altura sem cortar layout |
| Tooltip | on/off | Nome completo se truncado (até 4096 unidades); preservar tooltip original; nenhuma alteração no perfil Somente largura |
| Permitir nomes mais longos | instalação nova: on/256; off; upgrade com off salvo | Amplia apenas editor alvo; off preserva cap nativo e preferência salva |
| Limite ampliado | 0/1/256/4096 | Não reduzir original; validar persistência separada |
| Expandir editor | on/off | Alinhamento e seleção/cursor preservados |
| Shrink editor | on/off | Tamanho nativo no off, ajuste legível no on |
| Redução editor | 0/12,5/40% | Só se shrink ativo; viewport/caret seguros |

Também testar decimal inválido, vazio, negativo e fora da faixa; migração de settings 3.0.6. Renomear após 10 s de Task View aberto; scroll horizontal, cartões reciclados, criação/exclusão, troca de resolução mesmo DPI, troca monitor e orientação. Testar sem reabrir para revelar A05/A06. Não aceitar mudanças inesperadas nos títulos de janelas Alt+Tab. Incluir comparação de largura/altura do cartão e miniatura antes/depois.

## G4 — Nomeação estendida (A07, A15, A17–18, A24)
- [ ] Desktop descartável: instalar sem settings prévios, verificar opção on e limite 256; depois off para comparar o limite nativo; reativar on 256, digitar/colar além do original imediatamente, salvar, reabrir, reiniciar Explorer e reboot. Testar 0 somente em VM. Limite menor que nativo não diminui cap. Nomes com Unicode/IME, seleção, caret, rolagem, cancelamento Escape, troca de foco. Não inferir persistência por MaxLength.
- [ ] Alterar/reduzir limite e desativar com texto longo ativo e após commit. Nenhuma perda de texto. Se texto ativo exceder cap original, esperar fim da edição antes de restore; confirmar log de deferimento e retomada após perda de foco. Validar nome completo via reedição (não só tooltip). Teste de paste grande com limite razoável; monitorar latência/memória. Nunca usar nome de desktop contendo dados pessoais nos logs públicos.

## G4b — Regressões herdadas da 3.0.8
- [ ] Após 10–60 s de Task View aberto, renomear, criar/excluir e rolar até realizar controles novos. Confirmar `TARGET`, `RENAME_LIMIT` antes da entrada, máximo de três retries por epoch; nenhum loop de descoberta.
- [ ] Mudar resolução/orientação mesmo DPI, mover entre monitores, mudar escala e abrir nova sessão. Recaptura somente após ambiente estável (100 ms), uma por revisão; nenhuma realimentação da largura do rótulo. Verificar também modo sem mudança de DPI e host reutilizado.
- [ ] Selecionar Width only com NormalFont=32 e Wrap/Tooltip ativos: fonte/quebra/trimming/tooltip nativos inalterados, largura expandida. Em Custom com etapa 3 off e etapa 4 on, resultado normal quando cabe sem shrink. Comparar FIT e VERIFY.
- [ ] Testar fonte explícita inviável (32 DIP) e viável (8/12); retorno à nativa quando não cabe na linha. Garantir que o tamanho escolhido não afete campo de renomeação.
- [ ] Testar Auto/Star/sem colunas, botão oculto/hover/visível, alinhamento da miniatura, estilos de margem negativa e RTL em VM: falhar seguro nos casos não reconhecidos. Conferir se o fallback Stretch não aumenta o cartão.
- [ ] Testar texto longo, colagem, IME japonês/chinês e português, seleção, cursor, Escape, Tab, troca de foco. Shrink do editor suspenso durante composição quando a mensagem é observada; nenhum write de Text. Alterar configurações durante composição e verificar retomada.
- [ ] Teste de entrada excepcional >4096 unidades UTF-16 somente em VM; sem medição/cache/tooltip próprio integral, sem redução agressiva, sem travamento. Medir tempo e memória reais; limites são cooperativos, não garantia de latência.
- [ ] Forçar divergência via regra externa de largura/tooltip/binding em VM. Verificação não deve reescrever estilo contestado nem entrar em ciclo; contingência única após confirmação de shrink ineficaz é permitida. Nome alterado antes de VERIFY deve invalidar readback antigo. Tooltip próprio acompanha truncamento real; tooltip de terceiro permanece.
- [ ] Testar falha de cleanup somente em VM: confirmar `CLEANUP` e `END` com contadores; após retorno de thread responsiva, a restauração deve terminar normalmente. Thread não responsiva e edição longa ativa são riscos explícitos, não declarar sucesso silencioso.

## G4c — Regressões específicas da 3.0.10
- [ ] Verificar labels e editores em builds suportadas; WeakTarget direto/marshaled, se disponível. `TARGET skipped: weak reference unavailable` não pode ocorrer sistematicamente nos controles nativos esperados. Não converter ausência de weak reference em acesso por ponteiro não validado.
- [ ] Criar/fechar/rolar desktops repetidamente; após 20 desativações e reativações, comparar memória, threads e contadores de CLEANUP/END. Thread travada apenas em VM; não simular encerramento forçado do Explorer em ambiente de trabalho.
- [ ] Alterar fonte/tooltip/perfil durante edição longa; ajustes dos outros títulos devem aplicar sem reduzir cap ativo. Alterar cap e sair do editor; observar restauração segura ao próximo evento reconhecido; repetir com IME e perda de foco.
- [ ] Forçar divergência de medição em VM, sem regra concorrente sobre DP de fonte: duas leituras de shrink realmente truncado devem resultar em um único `terminal legibility fallback`; tamanho normal e wrap permitido, sem ciclo. Se a divergência ocorrer naturalmente em qualquer nome comum, reprovar até entender a causa.
- [ ] Comparar dois cartões com diferenças fracionárias de orçamento e fonte explícita viável/inviável; cache não deve reaproveitar orçamento diferente. Testar botão de fechar na mesma célula, hover e nome longo, sem sobreposição.
- [ ] Colar/editar nome vazio, Unicode, emoji, texto longo de mesmo comprimento, depois nome curto. Conferir que não há ajuste inútil, memória cresce dentro dos limites e nenhum Text é escrito pelo mod.
- [ ] Alterar configurações rapidamente, incluindo mudança durante resolução de símbolos e na abertura/fechamento. Último snapshot deve vencer; verificar bootstrap em cache quente/frio e diagnóstico após espera prolongada. Sem falso READY/END.
- [ ] Simular binding introduzido após intervenção em VM; mod deve ceder ownership e não restaurar sobre o binding/terceiro. Rever G2 com estilos concorrentes.

## G5 — Release (A04, A32–38)
- [x] Aceitação Windows considerada concluída para continuidade por instrução do usuário. A matriz fica disponível para regressões futuras; não transformar a ausência de novo registro nesta sessão em falha ou em evidência técnica.
- [ ] Confirmar autoria/proveniência/licença e perfil GitHub real; produzir captura sanitizada; montar o arquivo único `.wh.cpp`; passar CI oficial e o processo de revisão. A aceitação do usuário não substitui os requisitos de submissão do repositório.

## Registro de execução
Copiar `docs/WINDOWS_TEST_RECORD.csv` para cada rodada. Colunas: ID, build, Windhawk, ambiente/mods, settings, passo, esperado, observado, evidência, status (PASS/FAIL/BLOCKED/NOT_RUN), data. Anexar logs redigidos e imagens. Os registros individuais do CSV continuam sem execução independente nesta sessão; a aceitação de projeto foi concedida pelo usuário para prosseguir. Use a matriz somente se houver necessidade de reproduzir uma regressão. Testes portáveis constam em BUILD_STATUS.md e EVIDENCIAS_TESTES.txt.

## Verificação de distribuição (offline, complementar a G5)

- `python tools/verify_release.py` deve validar todos os arquivos e o fonte amalgamado antes da instalação.
- Após gerar o ZIP, `python tools/verify_release.py --check-zip CAMINHO-DO-ZIP` deve validar os nomes, CRC e hashes.
- O gerador de submissão só deve criar o diretório novo após receber login, nome público, confirmação da licença e URL de captura válida. A imagem deve ser inspecionada manualmente e o PR deve conter somente o `.wh.cpp`.
- Estas verificações não alteram os 56 cenários Windows no CSV e não constituem homologação do catálogo.

## Registro estruturado e preservação do pacote

Copie `docs/WINDOWS_TEST_RECORD.csv` para fora do diretório do projeto antes de preencher. Mantenha os 56 IDs, passos e critérios originais. Use `PASS`, `FAIL`, `BLOCKED`, `NA` ou `NOT_RUN`. PASS/FAIL requerem observação, data ISO, evidência e, nos testes Windows, ambiente/build/settings. BLOCKED/NA requerem justificativa e data. O modelo distribuído permanece NOT_RUN.

```powershell
python tools/validate_windows_record.py ../meus-testes-windows.csv
```

O validador verifica a estrutura, não reproduz Windows, nem autentica as evidências. Use `--require-all-pass` somente quando quiser verificar um registro completo de aprovação, inclusive os gates de publicação G5.


## Reteste focalizado obrigatório — 17/12/2026 (fonte 1dc35efb20c3…)
- T3-W07 (predecessor: parcial/reprovado pelo gate, 17 estados vazios marcados uncleaned) e T3-W08 (segundo ciclo limpo no predecessor): ambos NOT_RUN para o novo fonte. Ver a evidência integral em `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md`.
- Substitua somente o código pelo fonte atual, mantendo preferências. Capture log desde READY; Win+Tab e editar nomes; feche a visão e desative; reative e repita. No segundo ciclo, desative após edição, reative e abra/edite novamente. Mesmo PID, três READY 5/3, SHOW/FIT label+editor nos três, dois END com zeros. Não interrompa uma edição com texto não salvo sem poder recuperá-lo.
- Se viável, durante o uso normal bloqueie/desbloqueie a sessão (observação de owners transitórios, não reproduz necessariamente BioFeedbackUX.Frame); log `OWNER_REAP_EMPTY_DEAD` ou `CLEANUP EMPTY_DEAD` confirma classificação quando houver. Não provocar morte de owner, não exigir evento artificial. Registre se não ocorreu; teste portátil não prova o caso nativo.
- T3-W01/W02/W03/W04/W06/W10: smoke de compilação/ativação, nome curto/longo, edição, layout e lista como parte desse mesmo roteiro. Outros casos seguem owner-reported do predecessor; não apresentar como novos PASS. T3-W11: URLs pendentes.
- Execute `python tools/verify_third_review_evidence.py --probe evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt --runtime <novo-log>` com o fonte exato. Log do predecessor não pode aprovar o novo candidato. Não repetir probe nativo de entradas byte-idênticas.
- SCROLL-01 **DEFERRED**: extensão de input durante drag não é requisito da publicação 3.0.11; critérios e prova necessária em `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md`.
