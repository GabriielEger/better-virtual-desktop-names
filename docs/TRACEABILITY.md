> **Continuidade:** estado e evidência mais recentes em START_HERE.md e docs/CONTINUIDADE_MESTRE_2026-12-17.md. Os registros abaixo preservam o estado de sua data.

# Rastreabilidade — baseline 3.0.6 → 3.0.11

**Estado vigente — Empty Owner Ledger Hardening (17/12/2026).** Fonte `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`. O proprietário reporta funcionamento correto; log integral do predecessor `420707df…` confirma três READY, FIT label/editor, dois ciclos no PID 43656, 0 updateErrors e 0 abandoned em ambos; o primeiro END registrou 17 estados vazios de owners mortos (false-positive de restauração), o segundo END foi limpo. Gate T3-W integrado ainda parcial: novo candidato exige um reteste focalizado, não repetir a matriz funcional inteira. Probe isolado anterior N01–N10 PASS, 10/10 entradas inalteradas. Capturas originais recebidas, URLs RAW pendentes; contato externo não comprovado; política residual de live witnesses preservada. PR Draft no último estado verificado; nenhuma ação remota nesta rodada. Ver `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md` na raiz.

Correção focalizada de agendamento da ListView: solicitação diferida permanece ativa durante cooldown e caminhadas inline, sem depender de novos eventos de layout; cancelada se inelegível. Evidências atuais em `EVIDENCIAS_THIRD_REVIEW_SCHEDULING.txt`. O risco residual de unload permanece como documentado.

**Histórico — preparação da ressubmissão anterior (13/12/2026).** Fonte homologado preservado `7c79be3a1b2002df857ae3b5eb236e0e91cfa90b6ece430f219c1ea20f6c5f0c`. Proprietário: UX-01, hot attach, unload normal e oito cenários integrados finais PASS; probe atualizado N01–N07 PASS com log. Ver `docs/WINDOWS_FINAL_OWNER_2026-12-13.md` na raiz do projeto. A rodada funcional solicitada está concluída; não repetir sem mudança relevante. Não equivale à matriz exaustiva, a testes de falha forçada, Windhawk estável ou ARM64. Captura original e revisão oficial ainda pendentes; risco excepcional de espera no unload permanece explicitamente aberto. Ver `docs/SUBMISSION_HANDOFF.md`.

## Histórico anterior (não descreve o candidato atual)


> **Native Event Preparation:** coalescimento, retry, stop e witness qualificados em testes portáteis (`tests/deferred_events_test.cpp`); binding nativo, revogação HRESULT e owner HWND previstos no host experimental N01–N07 (NOT_RUN). R2 OPEN, não integrado.

> **Follow-up R2:** contrato de posse e revogação de tokens implementado somente em protótipo portátil; não altera A21 nem o comportamento em produção. Gate T03 preservado.


Fonte: `BASELINE_AUDIT_3.0.6.md`. IDs/prioridades imutáveis. **I** implementação local do escopo; **P** mitigação parcial; **R** preparação/validação de release. Nenhum status I implica homologação Windows. A homologação Windows é considerada aceita para continuidade por instrução expressa do usuário; não se inventam logs ou resultados individuais. A publicação ainda depende dos metadados e requisitos do repositório.

| ID | Prioridade | Status | Resultado e critério remanescente |
|---|---|---|---|
| A01 | P0 | I | Bootstrap por eventos com nova checagem throttled de DLLs via message pump enquanto pendente, inclusive se o loader não sinalizar; confirmar reboot, restart e primeira abertura. |
| A02 | P0 | I | HookSymbols oficial, uma resolução por DLL, 8 assinaturas literais de raiz/Show preservadas; 5 genéricas removidas em Transition 02; checagem executável/aliases. Duplicatas de mesmo nome podem resolver para endereço diferente da baseline; verificar capacidade e descoberta real, cache frio/quente e CI. |
| A03 | P0 | P | WeakTarget validado, referência ágil à referência fraca quando necessário, sem abandono deliberado de Entry; reaper fora do mutex; guard nas settings; diagnóstico após 2 s de espera de símbolos. Restauração só na thread proprietária. UI travada, edição longa ativa ou chamada síncrona em curso ainda podem impedir unload rápido/restauração integral. Não forçar thread termination; contrato documentado e matriz G2 disponível para regressão reportada. |
| A04 | P0 | R | Pré-submissão exige manifesto íntegro e fonte determinístico; @license GPL-3.0-only explícito, ferramenta de geração local exige login e nome público reais, confirmação de licença e URL direta de captura; identidade, autoria e proveniência confirmadas; capturas originais recebidas, URLs RAW públicas e CI do novo commit pendentes. Exportação sem variantes. |
| A05 | P1 | P | 8 s discovery window, bounded ordinary/forced scans, late target retry up to three per epoch, scoped input path; virtualized/late unseen targets still depend on available hook events. Test scroll/late rename. |
| A06 | P1 | I | Root identity, size, grid/card and DPI observed on request; stable 100 ms, once per independent environment revision. Display/DPI event and next session trigger. Verify multi-monitor and resize without re-opening. |
| A07 | P1 | P | Focused editor input observation before/after dispatch, IME composition suppresses editor shrink and configuration restore, setter retained. Native paths bypassing MSG/hooks remain integration risk; test IME/paste/selection. |
| A08 | P1 | P | Tooltip por truncamento real, duas leituras da mesma revisão e contingência única quando shrink não resolveu. Fonte normal validada, sem realimentação por ActualWidth. Mismatch em fonte normal e divergências de layout ainda precisam de evidência Windows. |
| A09 | P1 | I | Explicit display font must fit native single-line height; rejected override returns original. Editor normal remains native. Native font retains approved horizontal priority. Test extreme values. |
| A10 | P2 | P | Cache exige igualdade de budgets, conserva tolerância medida 0,1 DIP da baseline; readback detecta arredondamento, fallback limitado para shrink ineficaz. |
| A11 | P2 | I | Custom combined stage at original size now classified WrapNormal, only shrink if necessary; direct tests for both paths. |
| A12 | P1 | P | Explicit width falls back to Stretch in Auto/no column; native slot frozen, no parent writes. Actual card growth remains acceptance test. |
| A13 | P1 | P | Close rect físico também reserva a sobreposição em mesma célula, quando visível; reserva separada mantém regra de shortfall. Testar hover, margens e diferentes templates. |
| A14 | P2 | I | Reject expansion in negative-margin or RTL unknown coordinate geometry; native margin remains on recognized layout. Validate themes/RTL; unsupported geometry deliberately unchanged. |
| A15 | P1 | P | Editor normal font independent, opt-in shrink reserves 2 DIP for caret; actual TextBox template/viewport remains approximate. Validate scrolling/selection/IME. |
| A16 | P2 | I | Tooltip ownership isolated from layout; actual trim updates or removes only own tooltip, existing native/third-party preserved. Above 4096 units no own full tooltip. Test real hover. |
| A17 | P1 | P | Early verified target apply before focused input, bounded retry on exception and readback, never fight external value. First keystroke on unknown editor and model persist remain tests. |
| A18 | P1 | P | Cap pendente isolado de outras mudanças de layout; retry orientado a eventos e throttle. Não escrever Text. Desativação enquanto entrada longa focada pode deixar cap até Explorer restart; verificar no Windows sem perda. |
| A19 | P1 | I | WeakTarget armazena apenas referência fraca ágil ou agile_ref à referência fraca, falha segura antes de escrita; sem retenção deliberada de Entry, reaper fora do mutex. Testes mock de criação, expiração, marshal e Resolve; COM real e churn não reexecutados nesta sessão, com aceitação Windows do usuário para continuidade. |
| A20 | P1 | I | Guard nas settings; snapshot completo capturado com generation sob mutex antes do restore, publicado após sucesso; cap pendente independente, retry layout por geração/epoch, fallback IME sem editor focado. Config mock e contratos; confirmar alterações rápidas. |
| A21 | P1 | P | T03 removes loader interception and installs global dispatch only after symbol capability. Deferred, bounded scans and target observation remain; global hook overhead is unmeasured, p95/p99 Windows gate. |
| A22 | P1 | P | Transition 02 removes generic name/text hooks and their calibration/pointer checks. Root outputs and Show remain private ABI paths; actual build coverage and discovery tests remain required. |
| A23 | P1 | P | Transition 03 retains at least one root hook and one Show hook as activation prerequisites and requires dispatch installation before apply; fail-inactive retained. Generic name fallback removed; feature-specific discovery and compatibility need Windows evidence. |
| A24 | P1 | I | Limites existentes preservados; setter usa comprimento explícito de HSTRING e comparação limitada, mesmo comprimento acima do orçamento não rearma fit inutilmente. Sem dados de nome nos logs. |
| A25 | P2 | I | Cache RVA próprio removido; infraestrutura oficial. Medir cache real e resolução parcial. |
| A26 | P2 | I | Diagnóstico de weak reference recusada, Resolve e espera de worker; END informa `uncleanedThreadStates` e `disposedThreadStates`; removido contador de retenção que sempre acumulava zero. |
| A27 | P2 | I | No telemetry or persisted names; explicit memory limits and privacy/oversize behavior documented. |
| A28 | P1 | I | Width only preserves native typography and tooltip; explicit font display only; combined stage semantics and profile precedence documented; all 27 defaults mapped and tested via real Config mock. |
| A29 | P2 | I | Decimal parser extracted and bounded, direct tests with invalid/comma/dot/out-of-range values; actual config mock tests all 27 reads. |
| A30 | P1 | I | Master interno e logging próprio removidos, usando Windhawk. Migrar quem usava master interno desativado para toggle Windhawk. |
| A31 | P1 | I | @include explorer.exe e @architecture amd64; PID de shell e bootstrap implementados. Testar Explorer secundário. |
| A32 | P1 | P | Fonte determinístico e padrão de formatação preservado; módulos novos revisados e contratos de montagem. Formatação CI oficial ainda pendente; código C++ integrado sem linhas longas acima de 120 caracteres. |
| A33 | P1 | P | README externo/embutido, descrição e guias atualizados; screenshots públicos reais ainda pendentes. |
| A34 | P1 | P | Reexecução final 24/24 GCC/Clang, 12/12 ASan/UBSan e 65/65 Python na reexecução integral em extração limpa; suíte GCC/Clang e ASan/UBSan Clang, mocks de WeakTarget/Lifecycle/Config/Ownership e contratos; ver evidências. Compilador Windhawk/CI oficiais não reexecutados nesta sessão; aceitação Windows do usuário considerada para progressão. |
| A35 | P1 | R | Validador preserva IDs/critérios do CSV e exige campos de evidência, sem certificá-la; matriz de builds, DPI, tema e coexistência mantida como regressão futura; homologação aceita pelo usuário para continuidade. |
| A36 | P1 | R | Busca preliminar atualizada no catálogo e repositório; diferenças frente ao Taskbar Styler e CoverTabby documentadas no README e PR draft. Não prova ausência absoluta de overlap; confirmar novamente no PR. |
| A37 | P1 | R | SPDX e @license GPL-3.0-only coerentes com LICENSE anterior; ferramenta exige confirmação explícita; autoria, proveniência e créditos a confirmar. |
| A38 | P2 | P | ID preservado; gerador valida ID, metadados e formato/domínio da URL da captura; confirmar unicidade e screenshots no momento de submissão. |
| A39 | P1 | I | Verificação revisional com texto atual, aguarda alvo visível, ownership e tooltip separados; contingência única não usa largura renderizada como feedback. Verificar logs e visual no Windows. |
| A40 | P2 | P | Binding introduzido depois de Put marca registro contestado; não restaura sobre valor externo. Teste mock adicionado; recursos dinâmicos e escritores de valor idêntico continuam limitações. |

## Encerramento
A versão 3.0.10 consolida os pontos locais restantes e prepara o RC. O handoff final preserva todos os arquivos de src e o fonte integrado byte a byte, fecha a integridade pré-submissão e adiciona validação estrutural do registro de 56 cenários. Nenhum status de execução Windows foi promovido. Não há nova fase de revamp planejada. A03 mantém risco explícito de thread bloqueada/chamada nativa; A04 exige dados reais de autoria. Os demais P1 parciais são gates de integração documentados, não promessa de inexistência de bugs. A homologação Windows foi aceita pelo usuário para continuidade do projeto. A matriz permanece como roteiro de regressão, sem exigir nova rodada até que ele reporte defeitos. A 3.0.10 acrescenta controles numéricos/condicionais compatíveis com Windhawk 1.7.3/2.0, auditoria compile-time de objetos estáticos/thread-local e diagnóstico END sem contador fictício. Próxima ação: confirmar autoria/licença/perfil GitHub, captura sanitizada, CI e submissão de arquivo único. Nenhum achado foi removido.

## Revisão 3.0.11

A ampliação da entrada de renomeação é ativa por padrão (256 unidades UTF-16) em novas instalações. O motor, a política de extensão e a restauração permanecem iguais à 3.0.10; apenas o número de versão do log foi atualizado. Preferências persistidas não são sobrescritas.


**T3-01d — 17/12/2026:** registros de owner sinalizado, ambos ledgers vazios, restored=true e não abandonado são descartados antes do limite 32. CLEANUP EMPTY_DEAD somente quando essa ausência de obrigações é confirmada; falha anterior ou estado não vazio nunca é mascarado. Ver `WINDOWS_RUNTIME_INTAKE_2026-12-17.md`. SCROLL-01 pós-publicação, sem implementação nesta versão.

**T3-01e / R4-01 — 17/12/2026:** bounded dead-owner witness wait; explicit unsafe-lifetime residual, no quiet success. Production mock covers expiry at deadline, persistent witness, live→dead with independent timing, live unavailable beyond 1s, nonempty/defensive empty ledger. R4-02/T3-02 contact external; R4-03/T3-03 screenshots pending public URL; R4-04 single-file assembly cleanup verified. See FOURTH_REVIEW_RESOLUTION.md, AI_REVIEW_PR_8629_FOURTH_ORIGINAL.md and SUBMISSION_HANDOFF.md.
