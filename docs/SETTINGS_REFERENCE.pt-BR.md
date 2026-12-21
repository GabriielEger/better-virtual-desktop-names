# Referência avançada de configurações — 3.0.11

## Perfis e precedência

| Perfil | Etapas após maximizar largura útil |
|---|---|
| Adaptativo (padrão) | Fonte normal → shrink moderado em 1 linha → wrap com fonte normal → wrap + shrink |
| Legibilidade máxima | Fonte normal → wrap normal → wrap + shrink leve |
| Linha única | Fonte normal → shrink moderado |
| Quebra com fonte normal | Fonte normal → wrap normal |
| Somente largura | Expansão sem alterar fonte, quebra ou truncamento nativos |
| Personalizado | Etapas 2–4 e expansão configuráveis independentemente |

Presets usam 100% da largura segura e habilitam a expansão. Configurações de layout, fonte normal, altura e editor permanecem aplicáveis. Exceção: Somente largura preserva a tipografia nativa, mesmo com override de fonte. O editor possui fonte normal própria, independente do título. Override de fonte do título só é aceito se sua altura medida couber na linha. No Custom, habilitar a etapa combinada sem etapa 3 ainda permite quebra no tamanho normal quando couber, sem redução inútil. Os presets usam 10% de redução em uma linha, 15% com wrap (10% em Legibilidade máxima), piso de 11 DIP. O toggle de personalização dos limites faz os percentuais e piso informados valerem também para presets. Custom sempre usa os números informados. A fonte nunca é aumentada pelo piso. Não há shrink residual quando nenhuma etapa permite encaixe integral: contingência com fonte normal e reticências, tooltip quando disponível. O número efetivo de linhas depende da altura nativa, não há expansão intencional das miniaturas ou dos cartões.

## Referência dos 27 parâmetros

DIP = pixel independente de dispositivo. Campos decimais aceitam vírgula ou ponto; valores inválidos usam padrão e valores fora da faixa são limitados. No Windhawk 2.0, os decimais são controles numéricos e campos irrelevantes são ocultados conforme o perfil/opção. No Windhawk 1.7.3, os marcadores de compatibilidade são ignorados: os decimais aparecem como campos de texto, e as configurações irrelevantes continuam visíveis, mas são ignoradas pelo código.

| Parâmetro | Padrão | Faixa / condição |
|---|---|---|
| Perfil | adaptive | 6 perfis |
| Personalizar limites | Não | Presets; Custom sempre usa limites próprios |
| Expandir largura | Sim | Custom; presets forçam Sim |
| Largura útil | 100% | 25–100%; Custom; afeta orçamento do editor quando sua expansão está ativa |
| Preservar margem esquerda | Sim | Título e editor |
| Margem esquerda | 4 DIP | 0–24; apenas se não preservar |
| Folga antes de fechar | 2 DIP | 0–16 |
| Reserva mínima de fechar | 32 DIP | 16–80 |
| Medir botão fechar | Sim | Quando geometria disponível |
| Forçar largura explícita | Não | Avançado; fallback para Stretch em células Auto/sem colunas identificáveis |
| Fonte normal | 0 | 0=nativa; 8–32 DIP; somente título, ignorada em Somente largura ou se altura inviável |
| Shrink em linha única | Sim | Custom |
| Redução em linha única | 10% | 0–40%; Custom/override |
| Word Wrap | Sim | Custom |
| Word Wrap + shrink | Sim | Custom |
| Redução com quebra | 15% | 0–40%; Custom/override |
| Fonte mínima | 11 DIP | 6–32; Custom/override |
| Passo de redução | 0,25 DIP | 0,25–2 |
| Máximo de linhas | 2 | 1–3; limitado à altura nativa |
| Altura de linha | 115% | 100–160% |
| Altura máxima | 28 DIP | 0=nativa; 1–96; orçamento de quebra e validação de override, não força corte da linha nativa |
| Tooltip | Sim | Respeita tooltip/binding de terceiro; Somente largura não altera tooltip |
| Permitir nomes mais longos | Sim | Ativo em instalações novas; pode ser desativado |
| Limite ampliado | 256 | 0–4096; nunca diminui limite nativo |
| Expandir editor | Sim | Campo de renomeação |
| Shrink no editor | Não | Campo de renomeação |
| Redução no editor | 12,5% | 0–40%; se shrink no editor ativo |

A extensão de nomeação altera apenas `TextBox.MaxLength`. Zero remove o limite da entrada, não a validação de armazenamento do Windows. Use limite finito por padrão. Nomes existentes não são escritos/truncados pelo mod. A persistência e a restauração com editor aberto ainda precisam ser testadas. Quando o limite muda durante edição longa, somente a restauração do cap fica pendente; outras alterações de layout podem avançar, salvo composição IME observada. A retomada ocorre em eventos de entrada/foco, descoberta ou sessão subsequente, sem timer de edição. Termine ou cancele uma edição longa antes de desativar ou reduzir o limite: a restauração é adiada se houver entrada maior que o limite original em editor focado. O XAML documenta MaxLength para entrada; colagem e validação interna podem divergir.

## Diagnóstico e privacidade

Habilite o logging do próprio Windhawk caso precise registrar um problema. O mod não possui telemetria própria, não registra nomes de desktops nos logs e não modifica diretamente seus nomes armazenados. Os nomes podem permanecer temporariamente em memória para cálculo e cache. Consulte [Limites operacionais e diagnóstico](OPERATIONAL_LIMITS.md) para interpretar os eventos, entender a contingência tipográfica, os orçamentos de cache e as condições de restauração e descarregamento.


Preferências previamente salvas são preservadas; para utilizar o novo padrão de nomes longos, ative a opção se estiver desligada.
