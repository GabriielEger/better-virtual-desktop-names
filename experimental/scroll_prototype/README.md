# Scroll experimental — Task View
Protótipo de roteamento, separado do fonte Windhawk de publicação. O adaptador
RouteWheel recebe um ScrollViewer já identificado como a lista de desktops e
um PointerRoutedEventArgs no thread de UI. Move o offset horizontal com a
roda vertical, respeita limites e deixa o hover nativo intacto.

## Estado
A política numérica passou em GCC/Linux. O adaptador C++/WinRT não foi
compilado nem executado no Windows. Ainda falta conectar um handler ao root
comprovado de Task View, identificar origem/edição e revogar o evento no
owner com barreira de lifetime. O helper sozinho não habilita scroll no mod.
Eventos podem ser tratados por controles filhos antes de chegar ao root.
A integração deve ser opt-in e validada em build experimental independente.
Não instalar este header no Explorer isoladamente.

## Integração futura
Identificar o TaskViewTimeline/VirtualDesktopBar e o ScrollViewer de
DesktopsList por identidade e thread. Em evento de roda no root ativo,
verificar origem fora da lista e do editor, sem manipulação ou evento já
tratado. Chamar RouteWheel somente nesse contexto. Revogar no desligamento
na mesma STA e aguardar callbacks. Evitar hooks globais. Se o evento não
chegar às áreas desejadas, registrar limitação e investigar em protótipo.
Validar hover, lista, limites, roda em previews e espaço vazio, edição,
outros monitores, fechamento e dois ciclos de desativação.

## Teste portátil
g++ -std=c++17 -Wall -Wextra -Werror test.cpp -o scroll-test
./scroll-test
