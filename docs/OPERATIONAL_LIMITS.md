# Atualização SCROLL-01 + R4 — estado vigente (18/12/2026)

Candidato `19e88ead98d418e25ab76a8e1e83a84fe643a1693ad26ce5e3660c2e34b6b366` adiciona `experimental.ScrollAnywhere` (desligado por padrão, `false`). Quando desligado, nenhuma assinatura `PointerWheelChanged` é anexada. Quando ligado:
- Opera apenas via `UIElement::PointerWheelChanged` local no XAML root do Task View (`handledEventsToo = false`), sem `WH_MOUSE_LL`, sem `SendInput` e sem timers de polling adicionais.
- Fica inerte em layouts RTL (`FlowDirection::RightToLeft`), durante edição de texto/composição IME, sobre a faixa nativa de desktops, popups/flyouts/menus, sliders/scrollbars, containers verticais roláveis, com modificadores (`Ctrl`/`Shift`/`Alt`/`Win`), botões pressionados/drag, roda horizontal ou toque/caneta.
- Revoga a assinatura via ABI bruta (`IUIElement::remove_PointerWheelChanged`) na STA proprietária e contabiliza `CallbackWitness<1>` dentro de `DeadOwnerWitnesses` para nunca classificar erroneamente um owner com assinatura de scroll ativa como vazio.
- Eventos de log próprios do recurso usam o prefixo `SCROLL` (limitados por budget de diagnóstico para evitar flood). Ver `docs/SCROLL_IMPLEMENTATION_2026-12-18.md` e `docs/SCROLL_ACCEPTANCE_RECORD.csv`.

# Atualização R4 — estado preservado

Para o candidato atual, somente o caso dead-owner sinalizado com witnesses não zero tem grace period de 1 s por owner. O timeout registra CLEANUP DEAD_TIMEOUT, abandona registros sem destruí-los off-thread e não garante quiescência de delegates; release tardio pode falhar no Explorer. Um owner vivo inacessível ainda pode bloquear. Guardar log e reportar se a situação ocorrer, sem forçar falhas na sessão principal. Não interpretar erro/abandono como PASS. Ver FOURTH_REVIEW_RESOLUTION.md. O restante abaixo preserva limites históricos; consultar START_HERE.md.

# Limites operacionais e diagnóstico — 3.0.11

**Estado vigente — Empty Owner Ledger Hardening (17/12/2026).** Fonte `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`. O proprietário reporta funcionamento correto; log integral do predecessor `420707df…` confirma três READY, FIT label/editor, dois ciclos no PID 43656, 0 updateErrors e 0 abandoned em ambos; o primeiro END registrou 17 estados vazios de owners mortos (false-positive de restauração), o segundo END foi limpo. Gate T3-W integrado ainda parcial: novo candidato exige um reteste focalizado, não repetir a matriz funcional inteira. Probe isolado anterior N01–N10 PASS, 10/10 entradas inalteradas. Capturas originais recebidas, URLs RAW pendentes; contato externo não comprovado; política residual de live witnesses preservada. PR Draft no último estado verificado; nenhuma ação remota nesta rodada. Ver `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md` na raiz.

Correção focalizada de agendamento da ListView: solicitação diferida permanece ativa durante cooldown e caminhadas inline, sem depender de novos eventos de layout; cancelada se inelegível. Evidências atuais em `EVIDENCIAS_THIRD_REVIEW_SCHEDULING.txt`. O risco residual de unload permanece como documentado.

**Histórico — preparação da ressubmissão anterior (13/12/2026).** Fonte homologado preservado `7c79be3a1b2002df857ae3b5eb236e0e91cfa90b6ece430f219c1ea20f6c5f0c`. Proprietário: UX-01, hot attach, unload normal e oito cenários integrados finais PASS; probe atualizado N01–N07 PASS com log. Ver `docs/WINDOWS_FINAL_OWNER_2026-12-13.md` na raiz do projeto. A rodada funcional solicitada está concluída; não repetir sem mudança relevante. Não equivale à matriz exaustiva, a testes de falha forçada, Windhawk estável ou ARM64. Captura original e revisão oficial ainda pendentes; risco excepcional de espera no unload permanece explicitamente aberto. Ver `docs/SUBMISSION_HANDOFF.md`.

## Histórico anterior (não descreve o candidato atual)


> **Native Event Preparation:** nenhum novo callback em produção. Verificação de HRESULT e testemunhas de delegate implementadas em adapter de teste nativo, não compilado; quiescência e integração reais permanecem abertas. Política de término do executável isolado não pode ser aplicada ao Explorer.

> **Follow-up:** não há novo risco de callback em produção: protótipo de subscriptions excluído do build. Sua integração exige revogação nativa comprovada e quiescência; timeout ou retorno de UnhookWindowsHookEx não são garantia suficiente.


Este documento complementa o manual do usuário. Contém detalhes de diagnóstico, limites internos e condições em que a restauração pode precisar aguardar uma operação nativa.

> **Transição 01:** a recuperação de mensagens não aciona mais trabalho XAML. A lógica restante depende de DispatchMessageW e dos gatilhos Show, com risco de regressão em threads sem dispatch durante descoberta/limpeza. Ver registro de homologação e transição.


> Transition 02: a calibração e seus logs `TVPRO ABI verified` não existem neste candidato; não confundir a ausência da mensagem na versão nova com resultado da calibração histórica. Descoberta por referências fracas e observação pós-despacho têm limites cooperativos; `TVPRO CAPABILITY root=`, `ROOT`, `TARGET`, `VERIFY`, `RENAME_LIMIT` e `END` ajudam a verificar a cobertura real. O último hook global de mensagens e a restauração por wakeups/timeout permanecem; não alegar arquitetura por eventos ou eliminação de toda reentrância. Consulte [RUNTIME_TRANSITION_02.md](RUNTIME_TRANSITION_02.md).
> **Transição 03:** worker verifica shell/DLLs sem interceptar o carregamento; o intervalo de espera chega a 1 s e cessa em READY, falha terminal ou parada. Atraso de detecção mais resolução de símbolos pode exigir reabrir o Win+Tab. Não há prazo absoluto para resolução síncrona de símbolos; o unload ainda aguarda o worker. O despacho global só é instalado após capacidade resolvida. Eventos e garantia de revogação continuam abertos. [Gate vigente](RUNTIME_TRANSITION_03.md).

## Diagnóstico do Windhawk

Os logs próprios usam estes eventos:

| Evento | Significado |
|---|---|
| `WAITING` (antes `TVPRO WAITING`) | O shell ou os módulos necessários ainda não estão prontos. |
| `INFRASTRUCTURE` | Instalação dos hooks de descoberta e inicialização. |
| `CAPABILITY` | Resultado da descoberta das funções nativas necessárias. |
| `READY` | Inicialização funcional concluída. |
| `INACTIVE` | Processo Explorer não é a instância do shell ou o ambiente não é suportado. |
| `TARGET` | Controle de nome de desktop identificado. |
| `FIT` | Estratégia de dimensionamento calculada. É uma decisão prevista, não confirmação visual. |
| `VERIFY` | Leitura posterior do texto/estado efetivamente renderizado, vinculada à revisão atual. |
| `RENAME_LIMIT` | Leitura, alteração, adiamento ou falha do limite de entrada do editor. |
| `CLEANUP` | Tentativa de restauração dos estados pertencentes ao mod. |
| `END` | Resumo do encerramento: estados de thread não limpos e estados descartados. |

A contingência tipográfica só ocorre após duas leituras positivas de truncamento, vinculadas à mesma revisão, confirmarem que o shrink não resolveu o corte. Ela tenta uma única vez retornar à fonte normal validada, sem usar a largura renderizada como entrada de novos cálculos. Um mismatch com fonte normal permanece diagnosticável; não é corrigido por redução adicional automática.

## Limites de texto e cache

- O cache de fit é limitado a 256 entradas por thread e a 65.536 unidades UTF-16 de strings, além das chaves dos controles.
- Acima de 4.096 unidades UTF-16, o mod não mede/cacheia o texto nem fornece tooltip integral próprio; a contingência conserva a fonte nativa.
- Os nomes dos desktops não são escritos pelo mod nem incluídos nos logs próprios. Podem permanecer temporariamente em memória para medição e comparação.
- A resolução de símbolos é gerenciada pelo Windhawk. A chamada usada pelo mod é síncrona e não cancelável; uma desativação durante essa resolução pode aguardar sua conclusão.

## WeakTarget e propriedade dos controles

O mod só intervém quando consegue obter uma referência fraca verificável ao controle e, quando necessário, uma referência ágil à própria referência fraca. Falha de suporte ou de marshaling impede a intervenção. Falha de resolução é distinta de controle destruído. Uma propriedade que recebe binding ou valor externo depois da intervenção é marcada como contestada e não é sobrescrita durante a restauração.

## Renomeação longa e IME

O limite de entrada é separado do layout. Se o usuário estiver editando um nome maior que o limite original, a restauração do limite pode ser adiada para não truncar o texto em edição; as demais configurações de layout podem continuar sendo aplicadas. Composição IME observada suspende alterações incompatíveis. A retomada ocorre em eventos de entrada/foco, descoberta ou sessão subsequente, sem timer dedicado à edição. O Windows mantém a validação final do nome ao salvar; aumentar `TextBox.MaxLength` não garante persistência de nomes maiores.

## Descarregamento e recuperação

- Em unload normal, o mod fecha a admissão de novo trabalho, sinaliza e aguarda o worker de bootstrap, acorda as threads proprietárias para restaurar seus controles e espera a barreira de trabalho ficar ociosa antes de destruir os estados heap-owned.
- Não força a terminação de threads XAML. Uma chamada nativa em andamento ou uma thread de UI permanentemente bloqueada não pode ser interrompida com segurança; o unload pode aguardar.
- Quando Explorer encerra o processo, `Wh_ModUninit` pode não ser chamado. Os objetos globais/thread-local são mantidos trivialmente destrutíveis; o sistema operacional recupera o heap no encerramento do processo.
- Se a interface permanecer alterada após uma falha de restauração, salve o trabalho e reinicie o Explorer. Não use `taskkill /f` como prova de que os destrutores ou callbacks de unload foram executados.

Consulte `PROCESS_SHUTDOWN_AUDIT.md` para o contrato de armazenamento estático e `TEST_PLAN.md` para a matriz de regressão.

## Revisão 3.0.11

A ampliação da entrada de renomeação é ativa por padrão (256 unidades UTF-16) em novas instalações. O motor, a política de extensão e a restauração permanecem iguais à 3.0.10; apenas o número de versão do log foi atualizado. Preferências persistidas não são sobrescritas.


**T3-01d — 17/12/2026:** registros de owner sinalizado, ambos ledgers vazios, restored=true e não abandonado são descartados antes do limite 32. CLEANUP EMPTY_DEAD somente quando essa ausência de obrigações é confirmada; falha anterior ou estado não vazio nunca é mascarado. Ver `WINDOWS_RUNTIME_INTAKE_2026-12-17.md`. SCROLL-01 pós-publicação, sem implementação nesta versão.
