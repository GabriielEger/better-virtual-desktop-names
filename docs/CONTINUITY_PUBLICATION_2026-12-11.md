# Continuidade vigente — 3.0.11 / preparação de PR — 2026-12-11

> **Estado vigente — primeira revisão IA:** consulte [registro de ações](AI_REVIEW_PR_8629.md). As instruções anteriores de manter a arte no README, de código congelado e de revisão pronta estão superadas. A entrega atual é intermediária: documentação de overlap atualizada, arte removida localmente, runtime ainda inalterado. Não enviar novo commit nem solicitar revisão humana até resolver os gates.

> Registro histórico de recuperação. O procedimento de reprodução do rascunho abaixo é histórico e foi descontinuado: o fonte canônico já contém identidade e arte oficial; somente dois ZIPs são entregues. Não executar o trecho histórico com a ferramenta atual. Estado posterior de P1 e próximos gates: [PUBLICATION_GATE_2026-12-11.md](PUBLICATION_GATE_2026-12-11.md).

## Origem e integridade
- Developer recebido: 85 membros; SHA-256 `892c35eba78e115a624dbc8b827ca90f39562535d90c395c51e821d9b50defff`.
- Usuário recebido: 6 membros; SHA-256 `75a041c9c20c12a490e25a6bc5397e8bf1552cd17e86bdb07a8bf946d33e0d35`.
- CRC dos dois arquivos, manifesto Developer (84 arquivos + manifesto), montagem determinística e checksums Usuário aprovados; conteúdo público 6/6 igual ao gerador oficial. Fonte integrado igual nos dois pacotes, SHA-256 `ad9d1cb082dac09a50776a786cd5bae645625ac63ce0657e4081c30b45bc98d1`.
- Baseline de desenvolvimento integral 3.0.11; nenhuma baseline cumulativa ou reconstrutor necessário. O .wh.cpp personalizado mencionado na transferência não estava anexado separadamente; ambos os ZIPs tinham @author Eger e não continham @github ou imagem.
- 69/69 testes Python reexecutados e aprovados, incluindo 8 de submissão. C++ (24 execuções portáveis e 12 com ASan/UBSan) consta das evidências recebidas; não reexecutado nesta retomada porque runtime, settings e fontes de testes permaneceram intactos. Registro Windows validado: 56 NOT_RUN, 0 PASS/FAIL/BLOCKED/NA. Nenhum teste Windows/CI oficial realizado.

## Ponto recuperado
Fork público `https://github.com/GabriielEger/windhawk-mods`, branch main, confirmado por leitura pública em 2026-12-11. URL da arte aberta com sucesso na mesma data; mostra comparação Before/After estilizada. Não é captura técnica original. Não houve comparação de hash com arte anterior ausente. Busca pública do ID sem resultado explícito; consulta direta ao catálogo e PRs indisponível, unicidade não certificada.

## Rascunho regenerado (fora da árvore de desenvolvimento)
- ID `task-view-desktop-name-fix-pro`, versão 3.0.11, @author proposto Gabriel Eger, @github https://github.com/GabriielEger, GPL-3.0-only.
- Imagem: https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png
- Legenda adicionada: *Illustrative comparison based on screenshots, with AI-assisted visual styling. / Comparação ilustrativa baseada em capturas de tela, com tratamento visual assistido por IA.*
- SHA-256 do rascunho ` 8f5af83edf4b640bfa543ed9c0d53486c285ccb6a97549aa84bf5230a21b2207 ` (sem espaços). Apenas metadados e README embutido alterados. Removendo essas inserções e restaurando @author, conteúdo original exatamente recuperado; tudo após fechamento do README e após início dos settings idêntico.
- A função render do gerador existente foi usada para rascunho, sem chamar o CLI com --confirm-license. Não se presume confirmação do proprietário. A legenda bilíngue identifica o tratamento de IA. A arte é complementar, não satisfaz automaticamente a exigência oficial de screenshot/GIF demonstrativo em instalação normal. Obter captura real sanitizada antes da submissão; manter a arte escolhida se desejado.
- Para reproduzir exatamente o rascunho, executar na raiz Developer, em Python, sem alterar a baseline:

```python
from pathlib import Path
from tools.prepare_submission import render
source = Path('task-view-desktop-name-fix-pro.wh.cpp').read_text(encoding='utf-8')
url = 'https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png'
caption = '*Illustrative comparison based on screenshots, with AI-assisted visual styling. / Comparação ilustrativa baseada em capturas de tela, com tratamento visual assistido por IA.*'
marker = '\n![Task View with adaptive desktop names](' + url + ')\n\n'
output = render(source, 'GabriielEger', 'Gabriel Eger', url)
assert output.count(marker) == 1
with Path('../submission-preview.wh.cpp').open('x', encoding='utf-8', newline='\n') as f:
    f.write(output.replace(marker, marker + caption + '\n\n', 1))
```

## Gates e próxima ação
| Gate | Status |
|---|---|
| P0 — integridade | PASS local |
| P1 — nome público, proveniência, direitos GPL, declaração IA | Pendente confirmação explícita |
| P2 — imagem | Arte pública escolhida validada visualmente; captura real sanitizada pendente |
| P3 — catálogo/ID e Windows | Pendente evidência externa; aceitação interna de continuidade preservada |
| P4 — arquivo de submissão | Rascunho recuperado; não liberado para envio |
| P5 — PR, CI, IA e revisão | Não iniciado |
| P6 — publicação | Não iniciado |

Após confirmar P1–P3, gerar ou atualizar o arquivo único com a evidência visual real, preservar a arte como complemento, verificar equivalência da seção de código e settings, subir exclusivamente `mods/task-view-desktop-name-fix-pro.wh.cpp` ao fork, em branch dedicada, e abrir PR para main de ramensoftware/windhawk-mods. Não enviar ZIPs ao PR. Usar template de autoria e dados reais de teste. Corrigir CI, solicitar `/ai-review`, responder achados, repetir se necessário, depois `/ready-for-reviewer`. Merge e catálogo oficial são os critérios finais de encerramento. Nenhuma escrita em GitHub foi efetuada.

Referências verificadas: https://github.com/ramensoftware/windhawk-mods/wiki/Submission-checklist (05/12/2026), https://github.com/ramensoftware/windhawk/wiki/Mod-submission-review-process e README do fork público. Não reabrir runtime sem regressão demonstrada ou exigência concreta de revisão.

> Nota de continuidade (11/12/2026): o ID histórico registrado acima foi substituído pelo proprietário antes da publicação. ID vigente: `task-view-desktop-name-fixes`. Consulte [o gate atual](PUBLICATION_GATE_2026-12-11.md); não utilize os nomes de arquivo históricos para a submissão.

## Atualização após abertura do PR (11/12/2026)

PR [#8629](https://github.com/ramensoftware/windhawk-mods/pull/8629) aberto em rascunho pelo proprietário. O estado vigente e a correção do CI estão em [CI_PR_8629.md](CI_PR_8629.md), que prevalece sobre estados históricos pré-submissão. Não abrir outro PR.
