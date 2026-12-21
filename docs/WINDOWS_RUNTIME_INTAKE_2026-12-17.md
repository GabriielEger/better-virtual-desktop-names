> **Continuidade:** estado e evidência mais recentes em START_HERE.md e docs/CONTINUIDADE_MESTRE_2026-12-17.md. Os registros abaixo preservam o estado de sua data.

# T3-W — Intake do log integrado e Empty Owner Ledger Hardening — 17/12/2026

## Identidade e evidência (baseline integral R3)

- Developer ZIP SHA-256: `4536ccca4d9ef613550de6fd8fd16f0af7af9f6d71e6c8551517c7f6c4251c9f` (184 membros).
- Usuario ZIP SHA-256: `7863af5cf8adb1c13679ce4c8cb35fbdb65329c9d9cfce2da6743a5f91e9280a` (6 membros).
- Fontes idênticos nas duas edições; manifesto e build determinístico verificados. Baseline integral atual, sem cumulativo; originais preservados.
- Fonte predecessor: `420707df2ee049b9139ddc103868aba1f46ed45ec17368be289387c1e18e3158`.
- Fonte atual: `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`.
- Log integral fornecido pelo proprietário: `evidence/WINDHAWK_RUNTIME_420707df_2026-12-17.txt`. SHA-256 `3385be964717b795f81e00e500c9901c416e75b45aa8cb640d108b0d733f455f`; 1.528.010 bytes, 8.236 linhas, 8.235 linhas correspondentes ao mod/Explorer, PID único 43656. Ordem do arquivo preservada; horários atravessam períodos de uso e não permitem inferir duração cronológica total. Identidade do binário em execução não é provada pelo formato do log; a associação ao predecessor decorre da rodada solicitada e do relato do proprietário. Log bruto de manutenção privada, não anexar integralmente ao PR sem revisão de privacidade.
- Proprietário declarou: tudo funcionando corretamente. Isso sustenta qualificação funcional reportada, não valida visualmente todos os casos.
- Validador original executado contra fonte e probe exatos + novo log: exit 1, `REVIEW REQUIRED: Needs manual review: CLEANUP DEAD owner=26968 witnesses=0 abandoned=0 restored=0`. Resultado formal NÃO PASS. Não editar o log para obter aprovação.

| Evidência | Ciclo 1 | Ciclo 2 | Ativação 3 |
|---|---:|---:|---:|
| READY 3.0.11 xaml=5 host=3 | 1 | 1 | 1 |
| SHOW_REQUEST | 8 | 3 | 1 |
| FIT label | 555 | 225 | 115 |
| FIT editor | 553 | 309 | 115 |
| ROOT_LIST | 24 | 9 | 5 |
| ENDPOINT owner | 20 | 2 | 2 |
| CLEANUP begin / restored=1 | 3/3 | 2/2 | — |
| CLEANUP DEAD witnesses=0 abandoned=0 restored=0 | 17 | 0 | — |
| END discovered | 1104 | 438 | — |
| END updateErrors | 0 | 0 | — |
| END uncleanedThreadStates | 17 | 0 | — |
| END disposedThreadStates | 20 | 2 | — |
| END abandonedThreadStates | 0 | 0 | — |

Não há CLEANUP BLOCKED no log. O segundo END é limpo, mas o primeiro não satisfaz critérios. Houve reativação final e fitting no mesmo PID. Não se observa crash/restart nessa evidência. Não inferir que não houve qualquer outro problema de runtime, nem afirmar ausência de vazamento universal.

## Diagnóstico e correção mínima — T3-01d

1. Os 17 registros mortos do primeiro END correspondem a threads com witness zero e sem abandono. Pelo ramo existente de `CleanupOwners`, o único caminho morto não abandonado é `DisposeEmptyDead`: mapas `entries` e `pendingRoots` vazios. Vários registros iniciais foram explicitamente associados a roots `BioFeedbackUX.Frame` com ROOT_MISS; nem todos os 17 têm classe registrada (limite de logs). Não supor que todos são a mesma classe ou que houve alteração de UI nessas threads.
2. Erro de classificação: ramo morto zerava `restored` por falta de Detached, mesmo para ledger comprovadamente vazio. `Wh_ModUninit` incrementava uncleaned quando restored=false. O resultado 20 disposed / 0 abandoned indica disposição, não 17 objetos abandonados.
3. Risco adicional de longa sessão: `EnsureThread` coletava somente estados simultaneamente cleaned e mortos; um owner de descoberta sem ledgers mantinha slot até unload, podendo atingir limite 32 e impedir admissão de futuros owners. Não há comprovação de saturação no log (20 threads no primeiro ciclo).
4. `ReapableEmptyDeadOwner` (HardeningPolicy) faz curto-circuito: somente handle realmente sinalizado, ambos mapas vazios, restored=true, não abandonado. No registro sob mutex, reaper precede limite 32; libera apenas estado vazio e handle, sem Release de XAML em thread estrangeira. Log OWNER_REAP_EMPTY_DEAD. Cache contém apenas valores e strings HSTRING, não referências COM apartment-bound. Estado morto não vazio permanece no ledger.
5. Cleanup: somente ação DisposeEmptyDead com restored=true emite CLEANUP EMPTY_DEAD ... witnesses=0 abandoned=0 restored=1; falhas de restauração anteriores não são apagadas. Ação AbandonDead e espera com witnesses vivos são preservadas. Sem novos hooks, timers, delegates, alterações de fitting, templates, entrada, configs, imagens ou guardas de segurança.
6. Validador exige identidade do novo fonte, formato explícito de empty-dead, não duplicado ou sobreposto a owner vivo, zeros no END e reconciliação da quantidade de disposições. Mensagem antiga CLEANUP DEAD, witness não zero, abandono, falha de restauração ou count divergente continuam bloqueando. O novo marcador não retrovalida o log antigo.

## Validação e próxima ação

- Probe isolado PASS anterior: 10/10 hashes de entradas conferidos no candidato novo, inclusive EventRuntimePolicy e RecoveryTransport. Não executar probe repetido nem afirmar nova execução. O novo helper não faz parte do probe; não equiparar os resultados à qualificação dele.
- Testes portáveis e mocks de C++ e Python: conferir `BUILD_STATUS.md` e `evidence/PORTABLE_REGRESSION_2026-12-17.txt`. Nenhum Windows/MSVC ou runtime do fonte novo realizado neste ambiente Linux.
- T3-W07/W08: requer reteste focalizado em Windows, dois END limpos e terceira ativação (mesmo PID), logs de empty-dead somente se ocorrerem naturalmente. Smoke simples, não nova campanha de toda matriz. Ver TEST_PLAN.md.
- Depois: URLs RAW dos originais, contato e racional de lifetime ao mantenedor, PR manual, CI e AI review novos.
- R1: owner morto com witness persistente continua bloqueando; sem self-image pin ou timeout convertido em sucesso. Não provocar falha real do Explorer.
- Nenhuma interação remota nesta rodada.

## SCROLL-01 — solicitação de navegação durante drag / roadmap pós-publicação

Escopo assumido: Task View real (Win+Tab), não comutador de janelas Alt+Tab. Objetivo: arrastar uma janela de uma área de trabalho inicial até um desktop distante; usar a roda do mouse na área de previews ou vazia sem parar sobre tiles intermediários que podem mudar o desktop por hover. Scroll significa deslocar **a faixa de desktops**, não ativar um desktop nem enviar atalhos Win+Ctrl+seta.

Viabilidade: o código atual já encontra timeline, VirtualDesktopBar e DesktopsList, e tem infraestrutura de delegates com witnesses. Com Task View aberto sem drag, um handler de PointerWheelChanged no root exato e ChangeView no ScrollViewer do ListView seria um caminho plausível. Entretanto PointerWheelChanged é routed; controle filho pode tratar antes de o root receber, touchpad pode seguir lógica de manipulação sem esse evento, e a entrega durante drag nativo não foi comprovada. Não instalar hook global, simular roda/teclas, capturar mouse ou interceptar WM_MOUSEWHEEL indiscriminadamente. A captura durante drag e drag/drop são precisamente o objetivo do usuário: um handler que só funciona fora do drag não atende.

Referências consultadas (17/12/2026): Microsoft Learn UIElement.PointerWheelChanged, https://learn.microsoft.com/en-us/uwp/api/windows.ui.xaml.uielement.pointerwheelchanged ; ScrollViewer, https://learn.microsoft.com/en-us/uwp/api/windows.ui.xaml.controls.scrollviewer . A solução demanda qualificação de input, foco, captura, revogação e coexistência. O Task View Customizer (já objeto da revisão de overlap T3-02) é o local natural para propor comportamento de navegação; descrição pública relatou opção Prevent switching desktops on hover, que pode mitigar a necessidade do usuário, mas mod/compatibilidade não testados aqui: https://www.reddit.com/r/Windhawk/comments/1xkvl79/task_view_customizer_100/ . Não recomendar coexistência automática ou presumir que a opção resolve hover enquanto arrasta.

Decisão: **DEFERRED/PÓS-PUBLICAÇÃO**, não implementado. Pedido condicional do proprietário (somente se simples). Não ampliar superfície de input antes do fechamento 3.0.11 nem arriscar regressão de drag. Primeiro confirmar, em protótipo isolado de input e depois Windows real, se o evento chega durante drag. Se solução exigir hook amplo, mantê-la fora do mod de nomes. Discutir também com autor do Task View Customizer no contexto T3-02.

Critérios SCROLL-01 para futura aprovação:
- Win+Tab com lista transbordando: roda para ambos sentidos desloca horizontalmente a lista enquanto o cursor permanece sobre preview/área livre e durante drag, sem ativar desktops intermediários ou terminar drag; drop final correto.
- Sem efeito quando cabe tudo, nas bordas, quando Task View não está visível, em Alt+Tab, Explorer comum, outros monitores/roots, campo de renomeação/IME ou outro scroll nativo. Não duplicar scroll sobre a faixa original, preservar roda e drag normais, delta parcial/alta resolução e direção consistente.
- Sem ações sintéticas, alteração de hover global ou interferência com Task View Customizer. Opt-in padrão desligado se houver risco de mudança nativa; revisão de escopo antes de integrar.
- Teste Windows para drag sem soltura, múltiplos monitores, touchpad quando disponível (se não qualificado, declarar), desativação em uso, tokens/witnesses revogados, ciclos de unload limpos, revisão de overlap e CI.
