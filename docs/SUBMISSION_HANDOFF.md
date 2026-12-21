# PR #8629 — publicação manual, revisão R4 + SCROLL-01 (18/12/2026)

Candidato exato `19e88ead98d418e25ab76a8e1e83a84fe643a1693ad26ce5e3660c2e34b6b366`, versão 3.0.11; emitir apenas o single-file em `mods/task-view-desktop-name-fixes.wh.cpp` na branch do PR. Não publicar ZIP Developer inteiro no fork Windhawk. Nenhuma ação remota ocorreu.

**Status de homologação:** *Candidato experimental — pendente de qualificação runtime no Windows Explorer (`SCROLL-W01..W22`) e CI (`SCROLL-W22`).* A compilação oficial com o compilador Clang 20.1.3 do Windhawk (`x86_64-w64-windows-gnu`, C++23, `-Wall -Wextra`) passou com 0 erros e 0 avisos (`SCROLL-X01`), e toda a suíte portátil (`18/18` programas C++23 + suíte Python `unittest`) passou (`SCROLL-P01..P14`).

## Sequência (uma rodada)
1. **Teste local no Windows 11 / Windhawk (obrigatório antes de submeter SCROLL-01 no PR):**
   - Compile/instale o `task-view-desktop-name-fixes.wh.cpp` exato (`19e88ead...`) no Windhawk local.
   - Valide `SCROLL-W01` (opção `experimental.ScrollAnywhere` desligada = comportamento idêntico ao baseline) e `SCROLL-W02..W18` (opção ligada: rolagem da faixa de desktops sobre previews e fundo vazio, não-duplicação sobre a faixa/cards, respeito a edição/IME/menus/modificadores/drag, toggle dinâmico ON/OFF e 2 ciclos limpos de disable/re-enable no mesmo PID do `explorer.exe`).
   - Atualize `docs/SCROLL_ACCEPTANCE_RECORD.csv` com os resultados reais observados antes de reivindicar aceitação runtime.
2. No repositório público https://github.com/GabriielEger/better-virtual-desktop-names, branch main, confirme que estão hospedadas **na raiz** `evidence/TaskView_Before_original.webp` e `evidence/TaskView_After_original.webp` (originais intactos). URLs esperadas:
   - https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/TaskView_Before_original.webp
   - https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/TaskView_After_original.webp

   Antes de atualizar o mod, confirme ambas em janela anônima. Se os paths precisarem mudar, ajustar `Header.inc`, `README.md`, `README.pt-BR.md` e `PR_DESCRIPTION_TEMPLATE.md`, rebuild, atualização de hash/pin e manifesto; não editar só o artefato gerado.
3. Substitua o único arquivo mod (`mods/task-view-desktop-name-fixes.wh.cpp`) na branch do PR existente; sugestão de commit:

**Add opt-in Task View anywhere wheel scrolling and finalize R4 polish**

```
Add opt-in experimental.ScrollAnywhere (OFF by default) using XAML-local
PointerWheelChanged routing on the active Task View root with pure policy
clamping, 150ms burst reconciliation, STA-owned CallbackWitness tracking,
and checked raw ABI revocation. No global mouse hooks or synthetic input.
Preserves all R4 dead-owner cleanup bounds, single-file include hoisting,
and existing 27 settings defaults.
```

4. Substitua o corpo pelo conteúdo de `PR_DESCRIPTION_TEMPLATE.md` depois de verificar screenshots e resultados de teste no Windows. Se fez contato com o autor de Task View Customizer, inclua link real na seção Overlap. Mensagem pronta: `CONTACT_TASK_VIEW_CUSTOMIZER.md`. Confirme que o diff público contém um único mod, que o CI termina (`SCROLL-W22`) e que o fonte corresponde ao hash.
5. Use `PR_REVIEW_RESPONSE.md` (primeira parte; remova instruções entre colchetes) como comentário antes do comando `/ai-review`. Verifique o resultado efetivo e, sem novo item crítico, poste a segunda parte pedindo human maintainer.

## Pendências externas
- **SCROLL-W01..W22 (Windows Explorer + Windhawk CI):** ainda não executados nesta máquina; o candidato está pronto para teste imediato no Windhawk local.
- **R4-02/03:** explicação de overlap e imagens preparadas; disponibilidade pública das imagens e decisão de distribuição dependem de verificação manual/mantenedor.
- **R4-01:** o grace period de 1 s para dead-owner com witnesses não garante quiescência do delegate; human reviewer deve avaliar a aceitação.
