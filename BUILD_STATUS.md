# Estado vigente — 3.0.11 — SCROLL-01 Experimental Candidate (2026-12-18)

Fonte integrado SHA-256 `19e88ead98d418e25ab76a8e1e83a84fe643a1693ad26ce5e3660c2e34b6b366`. Compilação real do single-file no compilador Windhawk (`clang++ 20.1.3`, `x86_64-w64-windows-gnu`, C++23, `-Wall -Wextra`, `UNICODE`): **PASS (0 erros, 0 warnings)** (`SCROLL-X01`). Suíte portátil C++23 (`clang++ 20.1.3 x86_64 -Wall -Wextra -Werror -pthread -static`): **18/18 programas PASS** (incluindo `SCROLL-P01..P12`). Suíte Python: **132 testes PASS** (2 skips esperados no Windows; inclui `SCROLL-P13`). 4/4 módulos preservados e 10/10 entradas do probe histórico intactos. Qualificação runtime no Windows (`SCROLL-W01..W22`, `SCROLL-X02..X05`) e CI remoto **ainda NÃO executados**. Ver `docs/SCROLL_IMPLEMENTATION_2026-12-18.md` e `docs/SCROLL_ACCEPTANCE_RECORD.csv`.

---

# Estado anterior — 3.0.11 — Fourth Review Closeout (17/12/2026)

Fonte `228a7052c538fd41846e07c5a3c13170ddb3661c9e5944d67a0a1c3ab3dab079`. 16/16 GCC C++23, 127/127 Python; 23 resultados simulados de CleanupOwners e ASan/UBSan (LSan desabilitado). Probe isolado anterior revalidado, 10/10 inputs idênticos. Novo compile/runtime Windows e CI não executados. Ver FOURTH_REVIEW_RESOLUTION.md (docs/) e evidence/FOURTH_REVIEW_VALIDATION_2026-12-17.txt. DEAD_TIMEOUT não é resultado saudável; exige análise humana. URLs do README preparadas mas não verificadas; contato externo pendente. Próxima ação: SUBMISSION_HANDOFF.md.

---

## Histórico anterior (não é status do candidato vigente)

> **Continuidade:** estado e evidência mais recentes em START_HERE.md e docs/CONTINUIDADE_MESTRE_2026-12-17.md. Os registros abaixo preservam o estado de sua data.

# Estado vigente — 3.0.11 — Third Review Scheduling Hardening Candidate

**Estado vigente — Empty Owner Ledger Hardening (17/12/2026).** Fonte `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`. O proprietário reporta funcionamento correto; log integral do predecessor `420707df…` confirma três READY, FIT label/editor, dois ciclos no PID 43656, 0 updateErrors e 0 abandoned em ambos; o primeiro END registrou 17 estados vazios de owners mortos (false-positive de restauração), o segundo END foi limpo. Gate T3-W integrado ainda parcial: novo candidato exige um reteste focalizado, não repetir a matriz funcional inteira. Probe isolado anterior N01–N10 PASS, 10/10 entradas inalteradas. Capturas originais recebidas, URLs RAW pendentes; contato externo não comprovado; política residual de live witnesses preservada. PR Draft no último estado verificado; nenhuma ação remota nesta rodada. Ver `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md` na raiz.

Correção focalizada de agendamento da ListView: solicitação diferida permanece ativa durante cooldown e caminhadas inline, sem depender de novos eventos de layout; cancelada se inelegível. Evidências atuais em `EVIDENCIAS_THIRD_REVIEW_SCHEDULING.txt`. O risco residual de unload permanece como documentado.

- C++ e Python portáteis: resultados reais desta rodada em `EVIDENCIAS_THIRD_REVIEW_CONSOLIDATED.txt`.
- Histórico 15/12: o proprietário reportou T3-W01–T3-W10 concluídos antes da entrega do log. O log do predecessor foi recebido em 17/12 (ver estado vigente). A primeira tentativa do probe foi interrompida com 0xC000013A; a execução posterior passou N01–N10 + fence e RUN_PASS. CI novo: pendente; CI do commit anterior não se transfere automaticamente.
- Fitting, geometria, propriedade, perfis e defaults preservados; alterações na descoberta e lifecycle exigem a rodada final.
- Validador novo `tools/verify_third_review_evidence.py`: exige logs da versão atual, N01–N10 e dois ciclos completos no mesmo PID. Validador da segunda revisão permanece histórico.
- Capturas originais Before/After recebidas em evidence/; upload público/URLs RAW pendentes. Link/resposta do contato com autor ainda não registrado. Nenhum aceite externo presumido.


**Estado de 15/12/2026:** veja `docs/WINDOWS_THIRD_REVIEW_EVIDENCE_2026-12-15.md` para hashes das capturas, a tentativa interrompida histórica e a execução subsequente aprovada do probe, inspeção read-only do PR #8629 e gates remanescentes. O candidato local `420707...` ainda não está na branch do PR.


**Ciclo de hardening do runner — 15/12/2026:** o runner foi endurecido para distinguir `STATUS_CONTROL_C_EXIT` de falha real; o validador rejeita logs interrompidos. A primeira tentativa de Windows foi interrompida, mas uma execução posterior do mesmo candidato passou e está registrada abaixo. Python: 123 testes PASS; GCC C++: 16/16 PASS. Manifesto e montagem determinística: PASS. Ver `evidence/PROBE_RUNNER_INTERRUPTION_HARDENING_2026-12-15.txt` e `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`.

PR #8629 reconferido em leitura: open/Draft, `mergeable=true`, head ainda `f37d76f...`; arquivo e corpo remotos desatualizados em relação ao candidato local. Nenhuma alteração remota. Ver `docs/WINDOWS_THIRD_REVIEW_EVIDENCE_2026-12-15.md`.


**Native probe PASS — 15/12/2026:** MSVC 14.52.37025 / C++20 / C++/WinRT SDK 10.0.26100.0 / Windows 11 build 26300.0 AMD64. Dez hashes de entrada conferidos (10/10); `BUILD_PASS`; N01–N10 PASS; delivery fence PASS; quatro eventos com `S_OK` em label e editor (oito readbacks); `RUN_PASS`. Executável SHA-256 `0eb8249f9ab92b710b9d2adfd1c5b519f31abe26170ada423cdd311977868770`; log SHA-256 `d699974a9ac7d5cafed2200a98256a00c33481dd793ed133f87d4576e875c390`. Validação isolada do probe pelo `check_probe()` passou. Na rodada de 15/12 o validador combinado ainda não tinha o log integral; a rodada de 17/12 o recebeu, detectou a divergência e alterou a gestão de ledgers.

Portable regression rerun after evidence/manifest refresh — 15/12/2026: GCC C++23 `-O2 -Wall -Wextra -Werror -pthread` **16/16 programs PASS** (`evidence/PORTABLE_REGRESSION_2026-12-15.txt`); Python unittest **123/123 PASS** (`evidence/PYTHON_REGRESSION_2026-12-15.txt`). Exact integrated source preflight passed; deterministic assembly unchanged. These are portable tests/mocks, not Win32/XAML/Explorer runtime tests. No Clang or sanitizer run is claimed in this cycle.

## 17/12/2026 — resultado efetivamente executado (candidato atual)
- GCC C++23 -O2 -Wall -Wextra -Werror -pthread: 16/16 programas PASS. O runner padrão tentou Clang em seguida, mas clang++ não está instalado; não contar essa execução completa como PASS. Python unittest executado separadamente: 124/124 PASS.
- GCC ASan/UBSan nos dois testes afetados: ambos PASS usando detect_leaks=0; a primeira tentativa com LeakSanitizer falhou devido ao limite do sandbox (não é PASS de LSan). 136 casos de política + 100 concorrentes, incluindo 100 admissões de owners transitórios simuladas, 18 resultados simulados do CleanupOwners real. Logs em evidence/PORTABLE_REGRESSION_2026-12-17.txt e evidence/PYTHON_REGRESSION_2026-12-17.txt.
- Prova de preservação: de todos os arquivos src/ e experimental/, somente HardeningPolicy.hpp, Runtime.inc e OwnerCleanup.inc mudaram. 10/10 hashes das entradas do probe anterior permanecem iguais. Nenhum teste Windows novo, nenhuma CI remota nova.
- Log Windows do predecessor: 2 ciclos e 3 ativações mesmo PID, 17 flags uncleaned no primeiro END, 0 no segundo, ambos sem updateErrors/abandoned. Validador anterior REJECT. Não retestar o probe sem mudar entradas; retestar focadamente o fonte novo conforme TEST_PLAN.md.
