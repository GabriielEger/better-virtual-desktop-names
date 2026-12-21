# SCROLL-01 — Implementação, conformidade e registro técnico (2026-12-18)

## Identidade e baseline
- **Especificação normativa:** `BVDN-SCROLL-SRS-001` (`SCROLL_FEATURE_IMPLEMENTATION_SPEC.md`).
- **Baseline de referência preservada (R4 sem scroll):** `228a7052c538fd41846e07c5a3c13170ddb3661c9e5944d67a0a1c3ab3dab079`.
- **Candidato vigente (3.0.11 + SCROLL-01 padrão):** `33a6b3798084679b855c2e077f47aee801aa0b1b1e3cf56457bcddbf5eb71056`.
- **Postura de entrega:** feature padrão `navigation.ScrollAnywhere`, **ON por padrão (`true`)**, integrada neste mesmo PR #8629 conforme decisão explícita do proprietário após validação em uso real no Windows 11.

## Arquitetura implementada
1. **Política pura (`src/ScrollPolicy.hpp`):**
   - `ComputeTarget` usa `ScrollableWidth` nativo com `160.0 DIP` por entalhe de `120` unidades (`q = delta / 120.0`, `requested = offset - q * 160.0`), tolerância `0.01 DIP`, rejeição de `NaN`/`Inf`, offsets fora da faixa, `scrollableWidth <= 0`, `delta == 0` e `RTL` não qualificado.
   - `BurstState` + `EffectiveOffset` / `RecordAccepted` / `ResetBurst` conciliam rajadas rápidas durante a animação suave nativa (`disableAnimation = false`) dentro da janela de `350 ms` sem adicionar assinatura extra de `ViewChanged`, acumulando entalhes na mesma direção dentro do envelope `[min(lastObserved, lastRequested), max(lastObserved, lastRequested)]`, revertendo imediatamente a partir do `observedOffset` visual em inversões no meio da animação e resetando automaticamente em scroll nativo/externo, término ou expiração.
   - `EvaluateRoute` implementa exatamente a ordem normativa de §4.2 (21 códigos de rejeição) e `ShouldMarkHandled` exige `ChangeView` bem-sucedido e aceito antes de marcar `Handled(true)`.
2. **Adaptador nativo e descoberta canônica (`src/ScrollRuntime.inc`):**
   - Escopo restrito a `TaskViewTimeline` comprovado (`TimelineRoot`) -> `TimelineBar` -> `FindDesktopList` (`DesktopsList`) -> `FindDesktopListScrollViewer` (BFS limitada de 128 nós / 4 ms, pulando itens/cartões/`TextBox`, exigindo candidato único, mesmo `XamlRoot`, `HorizontalScrollMode != Disabled`, `FlowDirection == LeftToRight` e ancestralidade de `ItemsPanelRoot`).
   - Classificação de origem (`ClassifyWheelOrigin`, até 64 saltos): aceita somente eventos cuja cadeia alcança `surface` sem passar pela barra/lista/viewer/cartões ou por controles protegidos (`TextBox`, `RichEditBox`, `PasswordBox`, `Slider`, `ComboBox`, `MenuFlyoutPresenter`, `Popup`, `ScrollBar` ou outro `ScrollViewer` verticalmente rolável).
   - Exclusão de edição/IME (`HasActiveTextEditOrIme`), modificadores (`Ctrl`/`Shift`/`Alt`/`Win`), botões pressionados (arraste), dispositivo não-Mouse e roda horizontal.
   - Sem dependência da janela de descoberta de 8 s (`Session()`) durante o roteamento; funciona enquanto o Win+Tab estiver aberto e carregado.
   - Orçamentos de log separados: `scrollMoveTraces` (16 entradas) para movimentos rotineiros e batidas de borda (`NoMovement`) vs. `scrollTraces` (32 entradas) reservado para ciclo de vida (`bound`/`detached`/`skip`) e falhas (`changeview_rejected`, `handled write failed`).
3. **Ciclo de vida, settings e segurança (`src/Runtime.inc`, `src/OwnerEndpoint.inc`, `src/Lifecycle.inc`, `src/ProcessShutdownAudit.inc`):**
   - `scrollEnabled` atômico publicado imediatamente em `Wh_ModInit`, `Wh_ModSettingsChanged` e `Wh_ModBeforeUninit`, servindo como delivery fence imediato.
   - `ReconcileScroll` executa em `RunOwnerWork` independentemente de adiamento de `Tick()` por composição IME, garantindo revogação imediata quando desligado.
   - `ScrollWatch` usa `WeakTarget`, `CallbackWitness<1>`, `OwnerThread` e revogação via `IUIElement::remove_PointerWheelChanged` com verificação de `HRESULT`.
   - `DeadOwnerWitnesses` contabiliza `LiveScrollWitnesses` e `PendingRoot::Detach()` só conclui quando `ScrollWatch` e `RootWatch` estão ambos revogados sem witnesses vivos.
   - `scrollEnabled`, `scrollTraces` e `scrollMoveTraces` verificados em tempo de compilação em `ProcessShutdownAudit.inc`.

## Validação executada nesta rodada (2026-12-18)
- **Compilação real do mod single-file (`task-view-desktop-name-fixes.wh.cpp`):** **PASS** com o compilador oficial do Windhawk (`clang++ 20.1.3`, `-target x86_64-w64-windows-gnu -std=c++23 -O2 -Wall -Wextra`, `UNICODE`), **0 erros, 0 warnings** (`SCROLL-X01`).
- **Suíte portátil C++23 (`clang++ 20.1.3 x86_64 -Wall -Wextra -Werror -pthread -static`):** **18/18 programas PASS**, incluindo `scroll_policy_test.cpp` (`SCROLL-P01..P07`, 5.000 casos aleatórios com seed `0x5C0112026ULL`), `scroll_lifecycle_mock_test.cpp` (`SCROLL-P08..P11`), `config_mock_test.cpp` (`SCROLL-P12`), `lifecycle_mock_test.cpp` e `process_shutdown_static_test.cpp`.
- **Suíte Python (`unittest`):** **132 testes PASS** (incluindo `test_scroll_contract.py` / `SCROLL-P13`, `test_preservation.py`, `test_settings_migration.py`, `test_settings_ux.py`, `test_hardening_contract.py`, `test_public_package.py` e `test_release_package.py`), com 2 skips esperados em Windows.
- **Preservação:** 4/4 módulos de `tests/preserved_modules.json` intactos; 10/10 arquivos do probe nativo histórico intactos; 27/27 chaves legadas preservadas.

## Pendências antes da submissão final do PR #8629
- **Runtime real no Windows 11 (`SCROLL-W01..W22`) e probe isolado de eventos de roda (`SCROLL-X02..X05`):** ainda `NOT_RUN` — ver checklist em `docs/SCROLL_ACCEPTANCE_RECORD.csv`.
- **CI remoto do Windhawk (`SCROLL-W22`) e confirmação das URLs RAW das 2 capturas originais.**
- **Decisão do mantenedor humano** sobre o trade-off de `DEAD_TIMEOUT` (R4-01) e sobre overlap/distribuição (R4-02), além da avaliação do novo delegate `PointerWheelChanged` (opt-in, OFF por padrão).
