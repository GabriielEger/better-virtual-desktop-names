# Preparação para publicação Windhawk — 3.0.11

**Estado vigente — Empty Owner Ledger Hardening (17/12/2026).** Fonte `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`. O proprietário reporta funcionamento correto; log integral do predecessor `420707df…` confirma três READY, FIT label/editor, dois ciclos no PID 43656, 0 updateErrors e 0 abandoned em ambos; o primeiro END registrou 17 estados vazios de owners mortos (false-positive de restauração), o segundo END foi limpo. Gate T3-W integrado ainda parcial: novo candidato exige um reteste focalizado, não repetir a matriz funcional inteira. Probe isolado anterior N01–N10 PASS, 10/10 entradas inalteradas. Capturas originais recebidas, URLs RAW pendentes; contato externo não comprovado; política residual de live witnesses preservada. PR Draft no último estado verificado; nenhuma ação remota nesta rodada. Ver `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md` na raiz.

Correção focalizada de agendamento da ListView: solicitação diferida permanece ativa durante cooldown e caminhadas inline, sem depender de novos eventos de layout; cancelada se inelegível. Evidências atuais em `EVIDENCIAS_THIRD_REVIEW_SCHEDULING.txt`. O risco residual de unload permanece como documentado.

## Histórico anterior (não descreve o candidato atual)


> **Gate vigente — Windows Qualification Kit:** fonte T03 congelado; execute o probe isolado pelo lançador `QUALIFICAR_XAML_WINDOWS.cmd` no Developer e registre o gate T03. O kit não altera a submissão nem autoriza novo commit. R2 e R5 ainda abertos.


> **Native Event Preparation:** não liberar. Candidato local T03 permanece congelado; adapter e probe isolados não vinculados. R2, R1, R4 e R5 ainda exigem resolução; revisão de overlap R3 depende de mantenedores. [Gates](../experimental/README.md).

> **Follow-up:** mesma T03 para teste local, com protótipo Developer-only; nenhum handler XAML habilitado. Gate de publicação inalterado.


> **Bloqueio vigente:** Runtime Transition 03 é apenas candidato de teste local. R2 ainda aberto (hook de despacho/eventos/limpeza); R1 exige homologação da implementação revisada em versão estável, R3 aceitação de coexistência, R4 captura original, R5 arquitetura. Não atualizar PR #8629 até completar a implementação e qualificação. Ver [registro](RUNTIME_TRANSITION_03.md).


> **Estado vigente — primeira revisão IA:** consulte [registro de ações](AI_REVIEW_PR_8629.md). As instruções anteriores de manter a arte no README, de código congelado e de revisão pronta estão superadas. A entrega atual é intermediária: overlap atualizado, arte removida localmente e runtime alterado nas transições T01–T03; consulte o registro vigente. Não enviar novo commit nem solicitar revisão humana até resolver os gates.

> **Atualização de publicação:** [continuidade vigente](CONTINUITY_PUBLICATION_2026-12-11.md). A arte pública selecionada é complementar; não equivale a screenshot técnico.

Status: **candidato de publicação 3.0.11; não publicado; PR #8629**. Homologação parcial real conforme registro vigente; não há aceite global nem liberação automática de publicação.

## Requisitos oficiais consultados em 10/12/2026 e reconferidos em 11/12/2026

A retomada anterior está registrada em `CONTINUITY_2026-12-11.md` (histórico); estado vigente em `../BUILD_STATUS.md`. Para mod novo, preencher autoria no template; o changelog delimitado é destinado a atualizações de versões publicadas. CI oficial já iniciado; corrigir erros automáticos e justificar itens legítimos de revisão manual antes de `/ready-for-reviewer`. Ver [CI do PR #8629](CI_PR_8629.md). A busca anterior pelo ID antigo foi preliminar; o proprietário escolheu o novo ID e informou que não encontrou conflitos.

- [Submission checklist](https://github.com/ramensoftware/windhawk-mods/wiki/Submission-checklist) (atualizado em 05/12/2026).
- [Overlap with existing mods](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods).
- [Creating a new mod](https://github.com/ramensoftware/windhawk/wiki/Creating-a-new-mod).
- [Mod lifetime](https://github.com/ramensoftware/windhawk/wiki/Mod-lifetime).
- [Global objects and process shutdown](https://github.com/ramensoftware/windhawk/wiki/Global-objects-and-process-shutdown).

O PR deve alterar **exatamente um arquivo**: `mods/<mod-id>.wh.cpp`. O ZIP completo é o pacote de manutenção do projeto, não o conteúdo do PR. O repositório exige uma captura de tela/GIF real hospedada em `i.imgur.com` ou `raw.githubusercontent.com`, changelog orientado ao usuário, README enxuto, CI aprovado e o fluxo de revisão atual (`/ai-review`, correções e `/ready-for-reviewer`). A revisão final e o merge pertencem aos mantenedores; não presumir aprovação.

## Distribuição antes e depois da revisão oficial

A política de 1º de dezembro de 2026 prevê, no Windhawk 2.0 beta 1 ou posterior, a opção **Show external mods**. Um PR elegível entregue à revisão humana com `/ready-for-reviewer` pode aparecer nessa lista de mods ainda não revisados; não equivale a aprovação, merge ou publicação no catálogo oficial. Alterações posteriores só chegam a essa lista após novo `/ready-for-reviewer`; PRs classificados como potencialmente enganosos ou prejudiciais não são listados. Não usar esse mecanismo como substituto da homologação no Windhawk estável. Fonte: [Adapting reviews to the AI era](https://github.com/ramensoftware/windhawk-mods/wiki/Adapting-reviews-to-the-AI-era), consultada em 10/12/2026.

## Metadados e evidências do proprietário

Atualização: identidade, proveniência, créditos, direitos GPL-3.0-only e assistência ChatGPT confirmados em 11/12/2026. Ver [gate atualizado](PUBLICATION_GATE_2026-12-11.md).

- Login confirmado: `GabriielEger`; usar `// @github https://github.com/GabriielEger`.
- Autor público confirmado: `Gabriel Eger`; metadados confirmados integram a fonte canônica de ambas as edições.
- Direitos, proveniência e créditos confirmados pelo proprietário. `GPL-3.0-only`, SPDX e `LICENSE` estão coerentes entre si no pacote, mas a presença da licença não substitui a confirmação de direitos.
- ID definitivo pré-publicação: `task-view-desktop-name-fixes`, escolhido em 11/12/2026. O proprietário informou que investigou e não encontrou conflitos; não houve certificação independente. Reconferir se necessário antes do PR. O ID deve ser tratado como permanente após publicação.
- Criar uma captura real, sanitizada, da versão que será submetida. Não usar mockup, screenshot antigo de outra versão ou imagem que exponha nomes privados, calendários, abas ou documentos.

## Roteiro da captura pública (contingência se R4 exigir original)

1. Em um ambiente limpo com a versão efetiva do mod, use desktops de demonstração com nomes neutros (por exemplo `Reading`, `Projects and planning`, `Research and automation`, `Long project title with several words`). Use nomes que realmente exercitem os ajustes, sem dados pessoais.
2. Feche janelas que exponham e-mail, documentos, nomes de clientes, calendário e abas privadas; use aplicativos neutros para as miniaturas.
3. Capture Win+Tab com o mod ativo e perfil Adaptive. Se for útil, capture a comparação com o mod desativado, mantendo escala e nomes. Confirme largura, margens, fontes e comportamento do botão fechar.
4. Hospede somente a captura real e revisada em um domínio permitido. Teste o link direto em uma janela anônima. Não use a imagem privada da conversa, um mockup ou um screenshot de outra versão.

## Escopo e diferenciação

O mod trata especificamente a legibilidade dos nomes dos desktops virtuais no Task View: largura segura integral, prioridades de fonte normal/shrink/wrap/wrap+shrink, limites legíveis, preservação da margem nativa e extensão do limite de entrada ativa por padrão do editor. Não altera títulos de janelas do Alt+Tab.

O Windows 11 Taskbar Styler é uma ferramenta geral de personalização; este mod ajusta automaticamente os nomes nativos com quatro prioridades, em vez de depender de valores fixos de estilo. O CoverTabby substitui o Alt+Tab e oferece uma galeria própria opcional e experimental no Win+Tab (desativada por padrão), com controles de renomeação próprios; este mod preserva o Task View nativo e não altera a galeria do CoverTabby. A justificativa segue a opção oficial de conceito/implementação diferente — não é fork, versão mais simples ou correção desses mods. Pode coexistir com o Styler quando não houver regras concorrentes nos controles nativos. A decisão final pertence aos mantenedores. A justificativa técnica fica no PR, não no README público.

## Compatibilidade das configurações

As anotações `$float`, `$min`, `$max`, `$showIf` e `$hideIf` são escritas com o marcador `#!` recomendado oficialmente. Windhawk 1.7.3 ignora as linhas marcadas e conserva os campos compatíveis; Windhawk 2.0 alpha interpreta os controles numéricos e condicionais. O código lê os decimais como strings e aplica validação/clamp independentemente da versão do editor.

## Preparar arquivo único

Identidade e direitos já confirmados. A decisão vigente é manter a arte ilustrativa com aviso explícito em draft. Use o comando específico em SUBMISSION_HANDOFF.md. O comando abaixo permanece como contingência para captura original, após remover a arte e integrar o marcador `![Real Task View screenshot / Captura real do Task View](URL-REAL)`, reconstruir e regenerar ambas as edições.

```powershell
python build.py
python tools/verify_release.py --refresh-manifest
python -m unittest discover -s tests -p "test_*.py"
python tools/verify_release.py --zip ../Developer.zip
python tools/package_public.py --out ../Usuario.zip
python tools/prepare_submission.py --github-user GabriielEger --author "Gabriel Eger" --screenshot-url "URL-PUBLICA-DA-CAPTURA" --out ../submission-draft --confirm-license
```

A ferramenta de exportação exige identidade confirmada, URL de captura real já incorporada à fonte canônica, licença confirmada e manifesto íntegro. Rejeita a URL da arte ilustrativa como evidência real; a opção explícita `--allow-illustrative-draft` admite apenas a arte identificada para avaliação em draft, mantendo R4 aberto; não altera fonte nem cria variantes e recusa sobrescrita. A existência e a autenticidade da captura e os resultados Windows devem ser verificados pelo proprietário; o CLI não acessa a rede. A cópia opcional de staging é operação local, não um terceiro entregável.

## Distribuição limpa ao usuário

`python tools/package_public.py --out ../Better_Virtual_Desktop_Names_Public.zip` gera uma edição de instalação local com fonte integrado idêntico, guias EN/PT-BR, novidades, licença e checksums. Nenhum teste, log ou ferramenta de engenharia entra nesse ZIP. Direitos confirmados pelo proprietário; demais gates continuam aplicáveis antes da distribuição pública real. O PR oficial contém apenas o `.wh.cpp` canônico de ambas as edições, após liberação das evidências.

## Integridade do pacote de manutenção

- `python tools/verify_release.py`: verifica todos os arquivos contra `MANIFEST.sha256` e compara o fonte integrado com a montagem determinística, sem alterar arquivos distribuídos.
- Após alterações revisadas e testes aprovados: `python build.py`, `python tools/verify_release.py --refresh-manifest`, `python tools/verify_release.py --zip ../novo-pacote.zip`.
- `python tools/verify_release.py --check-zip ../novo-pacote.zip`: verifica nomes únicos, CRC e SHA-256 dos membros contra o projeto.
- O manifesto não inclui a si próprio, nem caches Python. A verificação detecta arquivos modificados, removidos ou extras; não é assinatura criptográfica de autenticidade. O ZIP inclui o manifesto e é reproduzível para a mesma árvore, versão do compressor e ambiente Python. Não sobrescreve ZIP existente.
- Entregar exclusivamente os dois ZIPs completos e sincronizados; o fonte integrado deve ser idêntico por SHA-256. O rascunho do PR fica na edição Developer. Apenas o arquivo `.wh.cpp` deve entrar no PR.

## Rascunho do PR

O template oficial está preservado em `docs/PR_DESCRIPTION_TEMPLATE.md`; para este novo mod, a seção de autoria indica o submitter com assistência de IA e ChatGPT. O template não deve ser removido nem substituído.


**Title:** Add Better Virtual Desktop Names

**Description:** Improves Windows 11 virtual desktop name readability in Task View with full safe width, bounded single-line font reduction, original-size wrapping, optional wrapped shrink, six fitting profiles and extended rename input enabled by default (256 UTF-16 units). Preserves native left margin by default. Independent of Taskbar Styler and does not modify CoverTabby's custom desktop gallery. Extended input changes the editor limit only; Windows may still reject or truncate saved names. Include actual tested Windows builds, Windhawk version, sanitized screenshot, author/provenance statement and the separate-concept rationale for Taskbar Styler and CoverTabby.

**Changelog for users:**
- Improves virtual desktop name readability with adaptive fitting profiles.
- Adds extended rename input enabled by default (256 UTF-16 units) and preserves native alignment by default.
- Preserves native layout and restores owned settings on normal disable; see recovery limitations.

## Fechamento

A aceitação Windows para progressão foi concedida pelo usuário; não repetir a matriz sem motivo. Para registrar evidências reais quando disponíveis, copiar o CSV de testes para fora do projeto e executar `python tools/validate_windows_record.py CAMINHO_DO_CSV`. O template imutável conserva 56 cenários; `--require-all-pass` é opcional e verifica apenas o status registrado, não a autenticidade da evidência. Não usar essa opção para presumir aprovação. O lançamento público ainda não está concluído enquanto faltarem captura sanitizada, evidência Windows, CI oficial e revisão/merge do repositório.

O arquivo `docs/PR_DESCRIPTION_TEMPLATE.md` contém o rascunho com a justificativa de separação e o template oficial preservado, incluindo a declaração de assistência de IA (`The submitter, with AI assistance` e `ChatGPT`). Revisar as caixas e o texto antes de colar no GitHub.
