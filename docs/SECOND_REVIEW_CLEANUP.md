> **Histórico:** substituído por `THIRD_REVIEW_RESOLUTION.md`. A retenção da própria DLL não existe no candidato vigente. Resultados e instruções abaixo referem-se apenas ao candidato anterior.

# Second Review Cleanup Candidate — PR #8629

**Estado vigente — Third Review Draft (13/12/2026).** Fonte `90178d3d8a9b1f7137354d7968ca1de252f327596ce7cb2b6d84fbe96ff31a3f` preservado integralmente. Probe atualizado N01–N07 + delivery fence PASS, seis hashes verificados. Runtime READY 5/3, fitting e unload/reativação no mesmo PID observados; três confirmações funcionais finais PASS do proprietário. Evidência automatizada estrita de dois ciclos continua PARCIAL (um END e um READY no trecho). Preparação de ressubmissão em Draft autorizada pelo proprietário, com limitação explícita; não representa aprovação final. Retenção excepcional, overlap e imagem dependem de decisão externa. Ver `docs/WINDOWS_SECOND_REVIEW_OWNER_2026-12-13.md` e `docs/SUBMISSION_HANDOFF.md`.

## Revisão original e escopo
`AI_REVIEW_PR_8629_SECOND_ORIGINAL.md`: íntegra do texto fornecido pelo proprietário, revisão do commit 113a6a7. Revisão reconhece remoção dos hooks globais/loader, cinco hooks genéricos, calibração, arquitetura x86-64 e registro da build testada. Dois apontamentos obrigatórios; dois dependem do mantenedor.

## 1 — Unload
- O `WM_NCDESTROY` anterior ignorava o resultado de `DetachOwner` e mantinha `cleaned` falso sem endpoint. Agora bloqueia entrega, encerra timer, tenta detach no owner, publica `Closing` / `Detached` / `Lost`; `cleaned=true` somente se detach completo. O retorno síncrono `kCleanup` continua com revogação/restauração, destruição de janela e ack.
- `Dead()` usa `WAIT_OBJECT_0` de handle real, não `!Alive()` (WAIT_FAILED não é morte). Coleções de owner só são inspecionadas após thread confirmadamente encerrada; contabilizam testemunhas de NativeElementEvents, RootWatch, EditorWatch. Estados mortos e vazios podem ser destruídos. Coleções não vazias podem conter referências XAML apartment-bound mesmo com witnesses expirados: não destruir em thread externa.
- O revisor sugere abandonar estado se witnesses persistem. Isso não preserva por si só a vtable, código de Invoke/destrutor dos delegates C++/WinRT; weak witness expirada não prova quiescência global. Para estado não juntado, reter uma referência do módulo via GetModuleHandleExW(FROM_ADDRESS), sem PIN, e reter o estado. `deliveryStopped` cerca todos os callbacks; `quarantined` bloqueia processamento do endpoint. `Wh_ModUninit` não destrói o estado abandonado. A imagem fica carregada/inativa até terminar Explorer. `Wh_ModInit` recusa a reativação da mesma imagem. Outra imagem do mod não é necessariamente impedida de iniciar; reiniciar Explorer antes de reativar/atualizar após ORPHAN. Não afirmar restauração se owner perdido. O custo é memória/handle/código retidos excepcionalmente, não unload completo. A retenção também protege o epílogo não juntado de NCDESTROY espontâneo em thread viva. Se adquirir referência falhar, esperar é mais seguro que liberar código potencialmente vivo. Sem forçar término, sem timeout-as-success, sem pin incondicional. Exige aceite do mantenedor e qualificação real.
- `OwnsEndpoint` valida PID, TID e userdata do HWND antes de envio/aviso. Sem mutex de registry durante SendMessage. Não criar timer thread-wide após perder HWND.
- Mantidas esperas síncronas no owner vivo ocupado e join do worker HookSymbols; revisão considera normais. Falha persistente de revogação com endpoint vivo, `WorkGate` não drenado, owner bloqueado durante Closing ou falha de retenção ainda podem bloquear; não inventar garantia de desativação em todos os estados. Não forçar TerminateThread no Explorer; execução real do fault path não realizada. A revisão não é aprovação do novo fallback.

## 2 — Símbolos
Removidos direct Source.put_Content, FrameworkElement.forward.add_Loaded, ReadPointerSlot/NativeLoadedInterface e slot ABI 43; cinco assinaturas Content e três Show preservadas. O forwarder put_Content funcional permanece. Logs anteriores mostraram xaml=5 host=3 e ambos opcionais ausentes. `TimelineBar`, priming e ajustes antecipados mantidos.

## 3/4 — Decisões do mantenedor
Overlap option 1 e arte comparativa com legenda assistida por IA preservados. Não declarar aceite, contato com autor, screenshot original ou suporte ARM64. Ajustada frase contraditória do README: ARM64 nativo não suportado por esta submissão x86-64. O proprietário pediu manutenção da imagem; nenhuma nova captura foi criada.

## Opcionais
Adiado refactor de LayoutUpdated para ContainerContentChanging, troca da API de hooks, poda de helpers/counters/includes, assertions, strings e prefixos: não modificar funcionamento homologado em uma correção de lifetime. Prefixo TVPRO e chaves tv3 preservam rastreabilidade e preferências. Potencial otimização exige medir custo e testar materialização/hover; não aceitar sugestão cegamente. Um segundo build Windows e Windhawk estável permanecem desejáveis, não executados.

## Roteiro de regressão executado pelo proprietário (cobertura conforme registro)
1. Em sessão descartável, executar `QUALIFICAR_XAML_WINDOWS.cmd`: novos hashes de adapter/probe; BUILD_PASS, N01–N07, marcador `PASS delivery fence while delegates retained`, RUN_PASS. Teste fence desliga entrega enquanto testemunhas continuam vivas, reabre para provar revogação real (não confundir ausência de trabalho com ausência de callback cru). Isolado, não qualifica Explorer.
2. Instalar novo fonte; READY xaml=5 host=3 nesta build (se variar, registrar). Win+Tab sem hover, reabertura, criar/renomear longo. Desativar com tarefa fechada e durante edição; restaurar, reativar no mesmo PID. Interromper bootstrap naturalmente se possível; não provocar morte/hang de threads. Guardar logs READY/SHOW_REQUEST/FIRST_FIT/CLEANUP/END; no ciclo normal retainedThreadStates=0, updateErrors=0 e uncleanedThreadStates=0. ORPHAN não é PASS de unload, registrar e reiniciar Explorer depois de salvar trabalho.
3. Se a regressão passar, atualizar exclusivamente mod .wh.cpp em branch existente, descrição, resposta; CI novo e /ai-review em Draft. Não usar /ready-for-reviewer até tratamento/aceite explícito.

## Coleta complementar — roteiro de evidência estrita, se necessário
- Use exatamente o fonte SHA-256 `90178d3d8a9b1f7137354d7968ca1de252f327596ce7cb2b6d84fbe96ff31a3f`. Se já instalado, não reinstale. O novo pacote de gate não altera fonte, configurações ou probe.
- Execute `QUALIFICAR_XAML_WINDOWS.cmd` somente se ainda não tiver o log completo desse probe (não confundir com o PASS anterior, sem fence). Aguarde o resultado final da execução e copie o arquivo indicado, `native-event-probe.txt`, não apenas o comando de compilação. Não apague os hashes nem os HRESULTs.
- Em sessão segura, salve os trabalhos. Feche o Task View; desative a versão anterior, habilite log detalhado e inicie uma coleta nova **antes** de ativar este candidato. Se a instalação demandar reiniciar Explorer, faça-o antes da coleta e comece a captura a partir de READY; para validar o gate, a sequência abaixo deve permanecer no mesmo PID, sem reiniciar o Explorer. Se não for possível capturar o primeiro READY, preserve o trecho disponível para análise manual.
- Ciclo 1: ativar/compilar, observar READY (esperado xaml=5 host=3 nesta build), Win+Tab sem hover, fechar/reabrir, criar/renomear longo, esperar eventos de título/editor, fechar Task View e desativar. Conferir restauração e END.
- Ciclo 2: reativar, Win+Tab e editar nome longo; desativar durante edição; conferir restauração e preservação de texto, END. Não forçar falhas ou morte de threads.
- Ciclo 3: reativar no mesmo PID, Win+Tab sem mover o mouse, confirmar fitting label/editor. Deixar mod ativo. Copiar o log integral da coleta em TXT (UTF-8 ou UTF-16 com BOM). Se falhar/houver ORPHAN, registrar log e interromper; não forçar repetição nem marcar PASS. Se necessário reiniciar após salvar trabalho.
- Enviar **dois arquivos**: log do probe + log Windhawk. Informar os seis resultados: compilação/inicialização; abertura/reabertura; criação/renomeação; desativação normal; desativação durante edição; reativação a quente. Informar build/versão Windhawk se mudaram. O teste visual não é inferido por FIRST_FIT.

Validação offline opcional (PowerShell ou CMD a partir da pasta Developer; caminhos com espaços aceitos):

```text
python tools/verify_second_review_evidence.py --probe "C:\caminho\native-event-probe.txt" --runtime "C:\caminho\windhawk-log.txt"
```

`--source` aceita o arquivo de instalação efetivamente usado, caso esteja fora do pacote. O verificador exige o SHA integral, seis hashes do probe, N01–N07 + fence, dois exit codes zero, oito S_OK, READY 5/3, dois ciclos de encerramento com ACK de owners e END sem erros/estados retidos, e fitting após a última reativação no mesmo PID. `LOG_STRUCTURE_PASS` significa somente coerência estrutural dos arquivos, não prova de instalação, autenticidade, primeiro frame, preservação de texto, cenários excepcionais nem aprovação do mantenedor. Formatos de log diferentes, outras builds ou evidência parcial exigem análise manual; não classificar automaticamente como falha funcional. O verificador não altera arquivos nem executa Windows. É opcional para o proprietário; o envio dos logs completos basta para análise.

Estado: resultados recebidos, análise manual favorável; coleta estrita parcial. Textos atualizados para ressubmissão em Draft com ressalva. Não marcar ready prematuramente. Retenção excepcional permanece sujeita a aceite externo.
