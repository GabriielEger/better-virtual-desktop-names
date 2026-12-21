# Início da continuidade — 3.0.11 — SCROLL-01 Experimental Candidate (2026-12-18)

**Leia primeiro este arquivo, depois `docs/SCROLL_IMPLEMENTATION_2026-12-18.md`, `docs/FOURTH_REVIEW_RESOLUTION.md` e `docs/CONTINUIDADE_MESTRE_2026-12-17.md`.**

- **Candidato vigente (SCROLL-01 integrado para o PR #8629):** fonte integrado SHA-256 `19e88ead98d418e25ab76a8e1e83a84fe643a1693ad26ce5e3660c2e34b6b366`.
- **Baseline integral anterior (R4 sem scroll, preservada intacta):** `228a7052c538fd41846e07c5a3c13170ddb3661c9e5944d67a0a1c3ab3dab079`.
- **Status atual:** **implementado e validado em compilação Windhawk + suíte portátil (18/18 C++23 Clang 20.1.3 x64, 132/132 Python); qualificação runtime no Windows (`SCROLL-W01..W22`, `SCROLL-X02..X05`) e CI remoto ainda PENDENTES.** Não declarar a feature qualificada em runtime até concluir a validação no Win+Tab real (`docs/SCROLL_ACCEPTANCE_RECORD.csv`).

### O que mudou em SCROLL-01
- Nova configuração experimental **desativada por padrão**: `experimental.ScrollAnywhere: false` (28ª chave; as 27 chaves legadas e os 6 perfis permanecem idênticos).
- Política pura determinística em `src/ScrollPolicy.hpp` (`ComputeTarget`, `EffectiveOffset` para rajadas rápidas, `EvaluateRoute`, `ShouldMarkHandled`, `AllowScrollDiscovery`) e adaptador nativo em `src/ScrollRuntime.inc` (`ScrollWatch` com `WeakTarget`, `CallbackWitness<1>`, `OwnerThread`, revogação via `IUIElement::remove_PointerWheelChanged`, classificação limitada de origem em `<= 64` saltos, exclusão de faixa/edição/IME/arraste/modificadores/RTL, deduplicação por `XamlRoot` e reconciliação independente de IME).
- Contabilização de testemunhas de scroll integrada em `DeadOwnerWitnesses`, `PendingRoot::Detach`, `OwnerCleanup` e `ProcessShutdownAudit.inc` (`scrollEnabled`, `scrollTraces`). Zero hooks globais de mouse ou entrada sintética.
- Os 10 arquivos de entrada do probe nativo histórico e os 4 módulos de `tests/preserved_modules.json` permanecem byte a byte intactos.

### Próxima ação
1. Instalar o candidato `task-view-desktop-name-fixes.wh.cpp` (`19e88ead...`) no Windhawk local e executar os testes reais em Win+Tab listados em `docs/SCROLL_ACCEPTANCE_RECORD.csv` (especialmente `SCROLL-W01..W14`, `W16..W19`, com atenção a `W02`, `W03` e `W18`).
2. Com os resultados reais registrados e sem falhas, seguir `docs/SUBMISSION_HANDOFF.md` para confirmar imagens RAW públicas, atualizar a branch do PR #8629, validar CI, solicitar `/ai-review` e encaminhar ao mantenedor humano.

Verificação local: `python tools/verify_release.py`; `python tests/run_tests.py --compiler clang++` (ou `g++`). Rebuild sempre a partir de `src/` com `python build.py`.
