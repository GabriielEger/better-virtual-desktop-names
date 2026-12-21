# Arquitetura e manutenção — 3.0.11

**Estado vigente — Empty Owner Ledger Hardening (17/12/2026).** Fonte `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`. O proprietário reporta funcionamento correto; log integral do predecessor `420707df…` confirma três READY, FIT label/editor, dois ciclos no PID 43656, 0 updateErrors e 0 abandoned em ambos; o primeiro END registrou 17 estados vazios de owners mortos (false-positive de restauração), o segundo END foi limpo. Gate T3-W integrado ainda parcial: novo candidato exige um reteste focalizado, não repetir a matriz funcional inteira. Probe isolado anterior N01–N10 PASS, 10/10 entradas inalteradas. Capturas originais recebidas, URLs RAW pendentes; contato externo não comprovado; política residual de live witnesses preservada. PR Draft no último estado verificado; nenhuma ação remota nesta rodada. Ver `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md` na raiz.

Correção focalizada de agendamento da ListView: solicitação diferida permanece ativa durante cooldown e caminhadas inline, sem depender de novos eventos de layout; cancelada se inelegível. Evidências atuais em `EVIDENCIAS_THIRD_REVIEW_SCHEDULING.txt`. O risco residual de unload permanece como documentado.

## Histórico anterior (não descreve o candidato atual)


> **Native Event Preparation:** código nativo experimental de binding/removal e host de qualificação fora do Explorer; coalescedor portátil e testemunha de delegate. Nenhuma alteração no runtime instalado. Consulte [adapter e limites](../experimental/README.md).

> **Follow-up:** protótipo portátil em `experimental/ElementEvents.hpp` (fora do build). Não altera a arquitetura T03 instalada. [Contrato e limites](../experimental/README.md).


> **Transição 03:** removido o hook de carregamento de DLLs; bootstrap em worker cancelável e instalação tardia do despacho. Cinco hooks XAML genéricos e calibração já removidos. DispatchMessageW, observação e Tick ainda existem. Nenhum delegate XAML persistente foi introduzido. [Registro vigente](RUNTIME_TRANSITION_03.md).

## Contratos de projeto
Mod independente de Taskbar Styler, sem XAML Diagnostics. Somente TextBlock/TextBox nomeados `VirtualDesktopNameBlock`/`VirtualDesktopCustomNameBlock` sob Grid#MainGrid e cartão `VirtualDesktopElementThemed`. Verificar nome, classe, parent e thread antes da aplicação; objeto reutilizado fora da hierarquia perde ownership. Não escrever nome, registry, miniaturas, altura externa, contêineres ancestrais ou títulos Alt+Tab. x64, assinaturas exatas, sem offset fixo; falha segura em capacidades desconhecidas. A baseline visual 3.0.6 orienta os defaults.

## Módulos
| Módulo | Responsabilidade |
|---|---|
| Header/Settings | Metadata, README e 27 chaves bilíngues |
| FitEngine/Profiles | Prioridade discreta, pisos, overflow, presets |
| StablePolicy/RefinementPolicy | Orçamento de geometria, request, ambiente/retry, parser, cache e restauração de cap |
| Config | Snapshot dos valores Windhawk; perfil precede switches Custom |
| Geometry | Slot nativo, colunas, margens, botão fechar; recusa coordenadas não reconhecidas |
| NativeMeasure | TextBlock XAML auxiliar; nenhuma inserção na árvore |
| Ownership/WeakTarget/RenameLimit | Propriedades reversíveis; valores tipados, referência fraca liberável e cap independente |
| Target | Estado por controle, chaves, cache, aplicação e verificação |
| Runtime | Estados por thread, orçamento de descoberta/trabalho e input |
| NativeHooks/Lifecycle | Assinaturas literais de raiz/Show, descoberta deferida, bootstrap/cache oficial, unload |

## Sequência e estabilidade
1. Bootstrap verifica shell e DLLs no worker, imediatamente e após espera cancelável de 125/250/500/1.000 ms. Aquisição parcial de referência é desfeita e repetida se módulo desaparecer. Após validar capacidade via HookSymbols, instala DispatchMessageW e aplica hooks; marca READY somente após aplicação bem-sucedida e se não estiver parando. Nenhum hook de loader ou de despacho é necessário enquanto aguarda os módulos. Nenhum PDB scan próprio. 8 assinaturas privadas candidatas (5 de raiz, 3 Show); uma ocorrência por literal pode divergir de builds anteriores.
2. Show nativo abre janela de descoberta de 8 s. A captura enfileira referências fracas sem caminhar árvore ou aplicar propriedades dentro da função interceptada. Fallback em outras threads limitado a 4 admissões/6 buscas por sessão e 128 nós/4 ms por busca; thread Show 8/12 e 2.000 nós/12 ms. Busca em largura por VirtualDesktopBar ou cartão nativo; no máximo três buscas por raiz, depois três varreduras iniciais (ou invalidação por entrada/geometry/content) espaçadas de 500 ms. Apenas barra comprovada é varrida fora da sessão, quando invalidada. O fallback de cartão prova a raiz, mas só percorre a raiz inteira durante a sessão. Orçamentos são cooperativos, não limites rígidos para chamadas XAML individuais.
3. Request expira em 1,8 s. O hook DispatchMessageW registra IME sem escrita antes da chamada nativa; somente o retorno do despacho externo executa ScanRoots/ProbeTracked/Tick. O probe é limitado a 16 entradas/5 ms por intervalo de 100 ms, sem escrever propriedades e sem rearmar repetidamente a mesma discrepância. Tick mantém 16 atualizações/12 ms cooperativos, duas amostras de geometria, verificação posterior e restauração existente. Não realimentar por largura renderizada do título. O despacho global e o polling local são transitórios, não equivalem a uma integração por eventos nem eliminam toda reentrância.
4. Default: largura segura, fonte original, shrink linha única (10%), wrap original, wrap+shrink (15%), piso de 11 DIP sem aumentar fonte menor; overflow mantém normal. Width only não escreve fonte/wrap/trimming/tooltip. Fonte explícita display é validada verticalmente; editor possui font nativa própria. Auto/sem colunas: largura explícita usa Stretch. Close rect físico quando visível, reserva de shortfall. Não modificar geometria com margens negativas/RTL não reconhecidos.
5. Cache por thread: 256 resultados e 65.536 unidades UTF-16 em strings das chaves; chaves por controle são separadas, 256 entradas/thread, 32 threads. Acima de 4096 unidades não medir/cachear nem criar tooltip integral; normal nativo e overflow conservador. Medição pode divergir de XAML real (fonts, escala e viewport). VERIFY depois de 100 ms quando há tráfego, com revisão/texto atuais; tooltip próprio acompanha IsTextTrimmed; mismatch não reprograma fit com ActualWidth. Duas confirmações positivas para shrink ineficaz acionam uma única contingência com fonte normal validada, wrap apenas se permitido pelo perfil e orçamento vertical. A revisão seguinte verifica tooltip, sem novo shrink. O cache exige igualdade dos orçamentos de largura/altura. Estilos contestados deixam de ser controlados.
6. Renomeação: cap independente, tentativa antes de input no editor conhecido e focado, retries limitados; input nativo observado antes/depois do dispatch, IME compõe sem shrink quando mensagens reconhecidas. Não altera Text/caret/seleção. O armazenamento do Windows é outra camada. Restauração do cap adiada se texto focado maior que original; mudanças de layout são independentes dessa pendência, com retomada do cap por evento e throttle de 250 ms. Sem garantia para todos os caminhos de IME.

## Concorrência e restauração
Config e generation publicados sob mutex; estado por thread, handles para término. WorkGate fecha novas operações antes de destruição. Ownership grava função de acesso à DP e valores tipados/scalars/enum/Thickness/HSTRING, sem reter DP nem IInspectable box. Operações reacquire DP na thread proprietária. Não sobrescreve bindings/valores contestados; rollback mantém matcher se setter falha após escrita. Tooltip ownership separado. Igualdade não prova autoria inequívoca, nem garante preservação de toda expressão de recurso. Mock cobre restauração nativa, unset/null, conflito e falhas. Unload aguarda worker síncrono, sinaliza threads e tenta restaurar por até 2 s (throttle 100 ms), fecha gate e aguarda operações em curso; não force thread termination. WeakTarget consulta suporte a IWeakReferenceSource antes de criar referência. Conserva a referência fraca diretamente se ágil ou usa agile_ref para a própria referência fraca; falha de obtenção/marshaling faz o alvo ser ignorado antes de escritas. Resolve apenas no thread proprietário; HRESULT de falha não é tratado como expiração. Reaper libera estados fora do mutex; não há abandono intencional de Entry. A liberação e afinidade COM real permanecem gates. Thread bloqueada e nome longo ativo podem exigir restart; A03 permanece condicionado à restauração de UI responsiva e teste real; nenhuma espera síncrona em curso é terminada à força. Não há callbacks XAML pendentes introduzidos pelo mod.

## Manutenção
Editar módulos em src, gerar com `python build.py`, não editar o arquivo amalgamado manualmente. Testar com `python tests/run_tests.py` (preflight verifica o arquivo integrado sem regenerá-lo); consulte BUILD_STATUS para limitações. `tests/preserved_modules.json` compara apenas módulos deliberadamente inalterados da 3.0.7; testes de regressão cobrem alterações intencionais em Geometry/FitEngine. `TRACEABILITY` preserva IDs de auditoria; `TEST_PLAN` e CSV registram Windows posterior. `RELEASE.md` define processo de submissão; não inventar autoria ou evidência. `tools/verify_release.py` verifica inventário, manifesto e fonte, além de gerar ZIP reproduzível e verificar o arquivo; `tools/prepare_submission.py` exige identidade, licença confirmada e URL de captura, verifica identidade e captura já incorporadas ao fonte canônico e exporta cópia idêntica fora do projeto, sem criar variante.

## Configuração e compatibilidade do editor Windhawk
`src/Settings.yaml` usa marcadores `#!` nas anotações Windhawk 2.0 alpha (`$float`, `$min`, `$max`, `$showIf`, `$hideIf`). No Windhawk 2.0 alpha, decimais aparecem como controles numéricos e campos contextualmente irrelevantes podem ser ocultados. No Windhawk 1.7.3, o marcador é tratado como comentário: os mesmos decimais continuam como strings/text fields, lidos por `Wh_GetStringSetting` e validados pelo parser com ponto/vírgula. Todos os valores também são limitados no código; a validação do editor não é uma barreira de segurança.

## Encerramento do processo
`ProcessShutdownAudit.inc` faz parte da montagem final e exige, em compilação, que os principais objetos com duração estática/thread-local sejam trivialmente destrutíveis. `Registry` e `ThreadState` são heap-owned; são destruídos no unload normal após a barreira de trabalho. Se Explorer encerra o processo sem `Wh_ModUninit`, o sistema operacional recupera o heap sem invocar destrutores de objetos COM/XAML em thread ou loader lock inadequados. Ver `PROCESS_SHUTDOWN_AUDIT.md`.

Operational diagnostics, text-cache limits, rename-input caveats and recovery steps are collected in `docs/OPERATIONAL_LIMITS.md` so the user-facing README stays focused.

## Revisão 3.0.11

A ampliação da entrada de renomeação é ativa por padrão (256 unidades UTF-16) em novas instalações. O motor, a política de extensão e a restauração permanecem iguais à 3.0.10; apenas o número de versão do log foi atualizado. Preferências persistidas não são sobrescritas.


**T3-01d — 17/12/2026:** registros de owner sinalizado, ambos ledgers vazios, restored=true e não abandonado são descartados antes do limite 32. CLEANUP EMPTY_DEAD somente quando essa ausência de obrigações é confirmada; falha anterior ou estado não vazio nunca é mascarado. Ver `WINDOWS_RUNTIME_INTAKE_2026-12-17.md`. SCROLL-01 pós-publicação, sem implementação nesta versão.
