# Historical build status — 3.0.10 (superseded by 3.0.11)

## Retomada em 11/12/2026

A transferência integral foi validada por CRC, SHA-256 e montagem determinística. Revalidação portátil: 24/24 programas normais, 12/12 sanitizados e 65/65 contratos Python, em rodadas complementares após interrupção por limite da ferramenta. Nenhuma execução Windows. Fonte e módulos inalterados. Consulte `docs/CONTINUITY_2026-12-11.md` e `EVIDENCIAS_RETOMADA_2026-12-11.txt` para detalhes e gates restantes.

## Estado e decisão de fechamento

- Baseline funcional Windows relatada/aprovada pelo usuário: 3.0.6.
- Base de engenharia: 3.0.9 Release Candidate → 3.0.10 Submission Candidate → entrega final local.
- Homologação Windows aceita para continuidade por instrução expressa do usuário. Não houve nova execução Windows nesta sessão; os 56 cenários do registro original permanecem `NOT_RUN`, sem resultados inventados.
- Código de execução congelado na 3.0.10: todos os arquivos de `src/` e fonte integrado iguais à candidata 3.0.10, byte a byte. SHA-256 do fonte: `31ca973c0d5c329dd8b1d3ce8cb4804b079eb98a93c0b873b2a5388173784297`.
- Não incrementar versão executável sem alteração real de runtime. A entrega final corrige o processo de validação, não as funcionalidades do mod.
- Ainda não publicado: autoria/proveniência/licença, perfil GitHub, captura pública, CI e revisão/merge oficiais permanecem pendentes. O roteiro está em `START_HERE.md` e `docs/RELEASE.md`.

## Evidência atual — 10/12/2026

| Teste | Resultado |
|---|---|
| `python tests/run_tests.py` | 24/24 programas C++ (12 por GCC/Clang), 65/65 contratos Python |
| `python tests/run_tests.py --compiler clang++ --sanitize` | 12/12 programas C++ ASan/UBSan, 65/65 contratos Python, sem apontamentos |
| Preflight de fonte integrado | Igualdade binária com montagem determinística antes de cada rodada |
| Contraprova de fonte divergente | Rejeição antes de invocar compilador; arquivo divergente permanece intacto |
| Registro Windows | 56 IDs únicos; validação estrutural, todos `NOT_RUN` |

C++23, `-O2 -Wall -Wextra -Werror -pthread`; ASan/UBSan e `-fno-omit-frame-pointer` na rodada de sanitização. Logs completos atuais: `EVIDENCIAS_TESTES.txt`, `EVIDENCIAS_SANITIZERS.txt`. Evidência estrutural da compatibilidade de settings em `EVIDENCIAS_SETTINGS_COMPAT.txt`.

Cobertura por compilador: 27 parâmetros (defaults e alterações, precedência, clamp e decimais); 6.110 verificações de fit; 58.221 de prioridade/margens; 8.435 combinações de perfis + 17 casos dirigidos; 126.482 de geometria/estabilidade; 16.797.702 casos de nomeação; 40.970 de restauração de cap; 104 de hardening + 100 rodadas concorrentes; 11 cenários de lifecycle com mocks; testes de WeakTarget, ownership, renomeação, bindings e armazenamento estático. Os 65 testes Python incluem montagem, contratos, settings, documentos, pacote, submissão, CSV e a nova contraprova de preflight. As 13 assinaturas privadas literais e seis perfis são preservados.

## Verificação complementar de entrega

- `EVIDENCIAS_ENTREGA.txt`: verificação em extração limpa do ZIP anterior, incluindo 65/65 testes Python, contraprova de membros especiais do ZIP e geração ponta a ponta do arquivo de submissão com dados sintéticos descartados. O verificador rejeita tipos não regulares e entradas criptografadas.
- Comparação binária de todos os módulos, fonte integrado e 12 programas C++ com a entrega anterior: iguais. Os resultados C++ e sanitizadores da tabela acima foram reexecutados na extração limpa. O runtime e os programas de teste não foram alterados após essa rodada.
- Guia de submissão atualizado para a opção *Show external mods* do Windhawk 2.0 beta 1 ou posterior. A listagem pré-revisão não equivale a merge nem à aprovação oficial.

## Alterações consolidadas da 3.0.10

- `Settings.yaml`: `$float`, `$min`, `$max`, `$showIf`, `$hideIf` com `#!` para compatibilidade: Windhawk 1.7.3 ignora anotações e mantém entrada de texto; 2.0 interpreta controles numéricos/condicionais. Validação/clamp permanecem no código.
- `ProcessShutdownAudit.inc`: assertions de destruição trivial para principais objetos estáticos/thread-local; Registry/ThreadState permanecem heap-owned. No encerramento do processo, SO recupera memória sem destrutores COM/XAML sob loader lock.
- `DisposeThread` retorna `void`; `END` registra `uncleanedThreadStates` e `disposedThreadStates`, em lugar de contador sempre zero.
- `verify_release.py`: inventário SHA-256 exaustivo, montagem determinística, ZIP sem sobrescrita, validação CRC/SHA-256, rejeição de arquivos extras/ausentes/alterados, colisões de nomes case-insensitive e symlinks.
- `prepare_submission.py`: exige manifesto íntegro, fonte determinístico, autoria/login reais, confirmação de licença e URL de captura; modifica somente metadados e README e verifica igualdade dos settings/runtime. Não publica nem verifica autenticidade da imagem.
- `validate_windows_record.py`: preserva IDs/critério e exige campos de evidência para PASS/FAIL; não executa testes Windows.
- `run_tests.py`: não regenera mais o fonte integrado antes de testar. Divergências interrompem a suíte. Após mudanças revisadas em `src/`, execute `python build.py` explicitamente antes dos testes. Evidências atuais substituem logs cumulativos para evitar redundância.
- Em relação à 3.0.9, somente Header, Lifecycle, Runtime e Settings diferem em `src/`; ProcessShutdownAudit é novo. Motor de fit, perfis, geometria, medição, ownership, WeakTarget, rename, target e hooks permanecem iguais. Documentos e ferramentas de manutenção atualizados.

## Limites e condições de lançamento

Testes portáveis e mocks não compilam/linkam o adaptador Windows/XAML completo nem demonstram a ABI privada do Explorer, loader lock, COM apartments, restauração real, desempenho de boot ou UI do Windhawk. A validação YAML é estrutural. A03 mantém limitação excepcional de UI bloqueada, edição longa ou resolução de símbolos em andamento: não forçar encerramento de threads, preservar segurança de memória e registrar falhas. Uma falha em operação normal deve ser corrigida com evidência. Não há novo revamp ou expansão de escopo planejados; a engenharia local é congelada nesta candidata até uma falha real ou exigência do review. A publicação e homologação integral não são certificadas. Nenhum PR, CI oficial, screenshot público ou dado de autoria foi inventado.
