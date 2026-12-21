# Melhores nomes de áreas de trabalho virtuais

**Deixe a Visão de Tarefas (Win+Tab) do Windows 11 muito mais fácil de ler e navegar.**

Dê nomes claros e descritivos a cada área de trabalho — sem espremer o texto em rótulos minúsculos
— e role suavemente a faixa de áreas de trabalho de qualquer ponto da Visão de Tarefas, inclusive
enquanto segura e arrasta uma janela para outro desktop. Tudo já vem pronto para usar, preservando
o visual nativo do Windows 11.

![Before and after / Antes e depois — illustrative comparison](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png)

Comparação ilustrativa baseada em capturas de tela, com apresentação visual assistida por IA; não é uma captura sem tratamento.

## O que você ganha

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

## Como usar

1. Ative o mod no Windhawk, no Windows 11 (x64; ARM64 não homologado).
2. Abra a Visão de Tarefas com **Win+Tab**. Se já estiver aberta ou o mod ainda estiver
   inicializando, feche e abra novamente após a inicialização.
3. Clique no nome de uma área de trabalho para renomeá-la (experimente `Planejamento de projetos e
   pesquisa` ou `Estudos — idiomas e anotações`), ou gire a roda do mouse em qualquer ponto da Visão
   de Tarefas — inclusive arrastando uma janela — para navegar suavemente entre seus desktops.

O perfil Adaptativo, a ampliação do limite de entrada e a rolagem suave em qualquer ponto já vêm
ativos em novas instalações.

## Personalize do seu jeito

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

## Informações úteis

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

## Instalação local

Se você possui o fonte avulso, crie ou abra um mod local no Windhawk, cole o arquivo `.wh.cpp`
integral na aba `mod.wh.cpp` e compile. Faça backup do fonte e das configurações anteriores e
desative versões duplicadas.

[English](README.md) · [Referência avançada de configurações](docs/SETTINGS_REFERENCE.pt-BR.md)
