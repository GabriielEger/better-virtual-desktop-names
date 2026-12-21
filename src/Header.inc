// ==WindhawkMod==
// @id              task-view-desktop-name-fixes
// @name            Better Virtual Desktop Names
// @name:pt-BR      Melhores nomes de áreas de trabalho virtuais
// @description     See more of your virtual desktop names in Task View (Win+Tab), with adaptive text fitting, longer names, and smooth desktop-row scrolling from anywhere.
// @description:pt-BR Veja mais dos nomes das áreas de trabalho no Win+Tab, com ajuste automático do texto, nomes mais longos e rolagem suave da faixa de desktops em qualquer ponto.
// @version         3.0.11
// @author          Gabriel Eger
// @github          https://github.com/GabriielEger
// @license         GPL-3.0-only
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lruntimeobject -lole32 -loleaut32
// ==/WindhawkMod==
// SPDX-License-Identifier: GPL-3.0-only

// ==WindhawkModReadme==
/*
# Better Virtual Desktop Names

**Make Windows 11 Task View (Win+Tab) effortless to read and navigate.**

Give every virtual desktop a clear, descriptive name—without squeezing it into tiny labels—and scroll
smoothly through your desktop bar from anywhere in Task View, even while dragging a window to
another desktop. Everything works out of the box while keeping the native Windows 11 look and feel.

![Before and after / Antes e depois — illustrative comparison](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png)

Illustrative comparison based on screenshots, with AI-assisted visual presentation; not an unmodified screenshot.

Comparação ilustrativa baseada em capturas de tela, com apresentação visual assistida por IA; não é uma captura sem tratamento.

## What you get

- **More readable desktop names:** automatically uses available width, reduces font size gently, or
  wraps text onto multiple lines only when needed—short names keep their normal native size.
- **Longer names out of the box:** the rename field allows up to 256 character positions by default
  (adjustable up to 4,096, or unlimited input). Windows still decides which names can be saved.
- **Scroll desktops from anywhere:** use the mouse wheel anywhere in Task View—over window previews,
  empty space, or even while holding and dragging a window—to smoothly scroll the virtual desktop
  row at Windows' native wheel pace.
- **Full name on hover:** hover over a shortened name to see the full text when supported.
- **Easier renaming:** a wider editing field gives you more room to type and review your name.
- **Six ready-to-use profiles:** works great on the adaptive default, with full customization when
  you want it.
- **Native Windows feel:** preserves the Task View layout, leaves Alt+Tab window titles untouched,
  and uses zero global mouse hooks.

## Get started

1. Enable the mod in Windhawk on Windows 11 (x64; ARM64 untested).
2. Open Task View with **Win+Tab**. If it was already open or the mod is still starting, close and
   reopen it once initialization finishes.
3. Click any desktop name to rename it (try `Project planning and research` or `Study — languages
   and notes`), or spin the mouse wheel anywhere in Task View—including while dragging a window—to
   glide through your desktops.

That's it. The adaptive profile, extended rename input, and smooth anywhere scrolling are enabled by
default for new installations.

## Make it yours

| Profile | What it does |
| --- | --- |
| Adaptive (default) | Uses available width, then gentle single-line reduction, wrapping at normal size, and finally wrapping with limited reduction. |
| Readability first | Favors wrapping at normal size. |
| Single line | Fits names on one line without wrapping. |
| Wrap at normal size | Wraps without reducing the font. |
| Width only | Uses more width without changing native typography. |
| Custom | Lets you choose the fitting behavior yourself. |

Open **Settings** to change the profile, text sizing, spacing, tooltip, rename, and navigation
options. Under **Navigation**, **Scroll virtual desktops from anywhere in Task View** is enabled by
default and can be toggled off at any time. You can also turn off longer names or choose a finite
input limit. A limit of 0 removes the rename field's input cap, not Windows' own validation. A
native limit already greater than the configured value is never reduced. Most characters use one
position; some, such as emoji, use more (UTF-16 counting).

## Good to know

- Designed for native Windows 11 Task View on x64; unsupported builds may leave it inactive.
- **Related mods:** Task View Customizer changes the broader desktop-list appearance and behavior
  (including scroll animation speed on the same desktop list); this mod focuses on per-name adaptive
  fitting, rename input, and XAML-local anywhere desktop-row scrolling. Taskbar Styler can apply
  fixed styles to the same controls, but cannot express the complete adaptive fitting strategy.
  CoverTabby provides a different switcher experience; its custom desktop gallery is not modified.
  Avoid competing rules or overlapping scroll settings on the same controls; running both together
  may alter scroll animation timing and compatibility is not guaranteed.
- Long names may still be rejected or shortened by Windows when saved. If a name cannot fit legibly,
  it may still show an ellipsis. The full-name tooltip is conditional on the available control and
  settings.
- Long names accepted and saved by Windows may remain after disabling the mod. Other Windows
  surfaces may display them truncated.
- Finish or cancel a long rename before reducing the limit or disabling the mod. Disable to return
  to the native appearance; if it does not fully return, save your work and restart Explorer.

No built-in telemetry or direct changes to stored desktop names.

---

## Português (Brasil)

**Deixe a Visão de Tarefas (Win+Tab) do Windows 11 muito mais fácil de ler e navegar.**

Dê nomes claros e descritivos a cada área de trabalho — sem espremer o texto em rótulos minúsculos
— e role suavemente a faixa de áreas de trabalho de qualquer ponto da Visão de Tarefas, inclusive
enquanto segura e arrasta uma janela para outro desktop. Tudo já vem pronto para usar, preservando
o visual nativo do Windows 11.

### O que você ganha

- **Nomes muito mais legíveis:** aproveita automaticamente a largura disponível e, apenas quando
  necessário, reduz suavemente a fonte ou quebra o texto em linhas — nomes curtos mantêm o tamanho
  nativo normal.
- **Nomes mais longos por padrão:** digite até 256 caracteres comuns no campo de renomeação
  (ajustável até 4.096 ou entrada sem limite). O Windows continua decidindo quais nomes podem ser
  salvos.
- **Role as áreas de trabalho de qualquer lugar:** use a roda do mouse em qualquer parte da Visão de
  Tarefas — sobre prévias de janelas, espaços vazios ou enquanto segura e arrasta uma janela — para
  rolar suavemente a faixa de desktops na cadência nativa do Windows.
- **Nome completo ao passar o mouse:** passe o mouse sobre um nome abreviado para ver o texto
  completo, quando suportado.
- **Renomeação mais confortável:** um campo mais largo facilita digitar e revisar o nome.
- **Seis estilos prontos:** funciona perfeitamente no modo adaptativo padrão, com personalização
  completa quando quiser.
- **Experiência nativa do Windows:** preserva o layout da Visão de Tarefas, não altera títulos de
  janelas no Alt+Tab e não usa ganchos globais de mouse.

### Como usar

1. Ative o mod no Windhawk, no Windows 11 (x64; ARM64 não homologado).
2. Abra a Visão de Tarefas com **Win+Tab**. Se já estiver aberta ou o mod ainda estiver
   inicializando, feche e abra novamente após a inicialização.
3. Clique no nome de uma área de trabalho para renomeá-la (experimente `Planejamento de projetos e
   pesquisa` ou `Estudos — idiomas e anotações`), ou gire a roda do mouse em qualquer ponto da Visão
   de Tarefas — inclusive arrastando uma janela — para navegar suavemente entre seus desktops.

O perfil Adaptativo, a ampliação do limite de entrada e a rolagem suave em qualquer ponto já vêm
ativos em novas instalações.

### Personalize do seu jeito

| Perfil | Resultado |
| --- | --- |
| Adaptativo (padrão) | Aproveita a largura, tenta redução suave em uma linha, quebra com fonte normal e depois quebra com redução limitada. |
| Legibilidade máxima | Prioriza a quebra com fonte normal. |
| Linha única | Ajusta o nome em uma linha, sem quebra. |
| Quebra com fonte normal | Divide o texto em linhas sem reduzir a fonte. |
| Somente largura | Amplia o espaço sem alterar a tipografia nativa. |
| Personalizado | Permite escolher individualmente os ajustes. |

Abra **Configurações** para alterar perfil, fonte, espaçamento, dica de nome completo, renomeação e
navegação. Em **Navegação**, **Rolar áreas de trabalho em qualquer parte da Visão de Tarefas** já
vem ativado por padrão e pode ser desativado a qualquer momento. Também é possível desativar os
nomes longos ou definir um limite finito. O valor 0 remove o limite do campo, não a validação do
Windows. Um limite nativo que já seja maior que o configurado nunca é reduzido. A maioria dos
caracteres ocupa uma posição; alguns, como emojis, ocupam mais de uma (contagem UTF-16).

### Informações úteis

- Feito para a Visão de Tarefas nativa do Windows 11 x64; builds incompatíveis podem manter o mod
  inativo.
- **Mods relacionados:** Task View Customizer personaliza a aparência e o comportamento geral da
  lista de áreas de trabalho (incluindo a velocidade da animação de rolagem na mesma lista); este
  mod se concentra no ajuste adaptativo de cada nome, na entrada de renomeação e na rolagem local
  do XAML em qualquer ponto da Visão de Tarefas. Taskbar Styler permite estilos fixos nos mesmos
  controles, mas não expressa toda a estratégia de ajuste adaptativo. CoverTabby oferece outra
  experiência de alternância; sua galeria personalizada não é modificada. Evite regras concorrentes
  ou ajustes de rolagem sobrepostos nos mesmos controles; usar ambos juntos pode alterar o tempo da
  animação de rolagem e a compatibilidade não é garantida.
- O Windows ainda pode rejeitar ou encurtar um nome ao salvar. Quando não houver espaço suficiente,
  as reticências podem permanecer. A dica de nome completo depende do controle e das configurações.
- Nomes longos aceitos e salvos pelo Windows podem permanecer após desativar o mod. Outras
  interfaces do Windows podem exibi-los truncados.
- Conclua ou cancele uma renomeação longa antes de reduzir o limite ou desativar o mod. Desative
  para voltar à aparência nativa; caso não retorne completamente, salve o trabalho e reinicie o
  Explorer.

Sem telemetria própria ou alterações diretas nos nomes armazenados.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
/*__SETTINGS__*/
*/
// ==/WindhawkModSettings==

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <windhawk_utils.h>
#include <winstring.h>
#include <array>
#include <atomic>
#include <cwchar>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>
#include <type_traits>
#include <winrt/base.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif
#include <winrt/Windows.Devices.Input.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Data.h>
