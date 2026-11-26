# Proposta para cenários aleatórios

O sorteio e a interface de terminal estão implementados para o mapa fixo
10 por 10 no executável `r2d2-robot`; ver [guia](terminal-robot.md).
Dimensões configuráveis, obstáculos e demais controles são propostas futuras.
Em 26/11/2026, o usuário delimitou a origem à região inicial
de aproximadamente 30% do mapa, antes do meio, e a distância entre 60% e 100%.
O arredondamento e a referência matemática abaixo explicitam a interpretação
adotada para revisão.

## Entrada e critérios

| Campo | Comportamento proposto |
| --- | --- |
| Tamanho único, como 9 | Grade 9 por 9 |
| Linhas e colunas, como 9 por 7 | Grade retangular 9 por 7 |
| Modalidade | Ida ou ida e volta |
| Região de A | Canto superior esquerdo: primeiras aproximadamente 30% das linhas e colunas, antes do meio |
| Distância mínima | Medida em células do menor caminho entre A e B |
| Faixa de distância | Entre 60% e 100% do alcance máximo a partir do A sorteado |
| Semente | Permite repetir o mesmo sorteio para apresentação e testes |
| Orientação inicial | Estado explícito do robô, separado da escolha de A e B |

### Região inicial e arredondamento

As coordenadas da interface começam em 1. Para L linhas e C colunas, usar
`1 <= linhaA <= min(ceil(0.3 * L), floor(L / 2))` e
`1 <= colunaA <= min(ceil(0.3 * C), floor(C / 2))`.
São necessárias pelo menos 2 linhas e 2 colunas para essa delimitação.
Arredondar para cima permite uma região útil em mapas pequenos: os 30% são
aproximados por células inteiras. O limite de metade preserva a restrição
de não alcançar o centro em dimensões ímpares.

| Grade | Linhas permitidas para A | Colunas permitidas para A |
| --- | --- | --- |
| 5 por 5 | 1 a 2 | 1 a 2 |
| 10 por 10 | 1 a 3 | 1 a 3 |
| 9 por 7 | 1 a 3 | 1 a 3 |

As duas condições são simultâneas: em 10 por 10, A=(3,3) é permitido;
A=(3,8) e A=(8,3) não são. B é escolhido depois e não está limitado à
região inicial; deve respeitar a faixa de distância.

### Distância a partir de A

Definir `Dmax(A)` como a maior distância de menor caminho de A a uma célula
alcançável. Selecionar B com `ceil(0.6 * Dmax(A)) <= d(A,B) <= Dmax(A)`.
Isso é uma faixa de aceitação de destinos; não exige sortear um percentual
contínuo nem executa o trajeto automaticamente. A referência por origem
substitui a sugestão anterior de usar o diâmetro global e evita um limite
inatingível quando A está afastado da borda.

Na grade livre, `d(A,B) = abs(linhaA-linhaB) + abs(colunaA-colunaB)` e
`Dmax(A) = max(linhaA-1, L-linhaA) + max(colunaA-1, C-colunaA)`.
Em 10 por 10, A=(3,3) tem alcance máximo de 14 células e B deve estar entre
9 e 14 células. A=(1,1) tem alcance máximo de 18 e faixa entre 11 e 18.
Em 5 por 5, A=(2,2) tem faixa entre 4 e 6 células.

O diâmetro global de uma grade livre é `(L - 1) + (C - 1)`. Para 8 por 8,
ele continua sendo 14 células; apenas A em um canto alcança esse máximo.
Giros não contam como células percorridas. `move(9)` é uma instrução que
percorre 9 células; portanto quantidade de instruções não mede a distância.
Na modalidade ida e volta, a restrição vale para o trajeto de ida; voltar
pelo mesmo caminho dobra a distância percorrida.

## Algoritmo proposto

1. Validar dimensões, proporção e distância solicitada. Não aceitar distância
   impossível silenciosamente nem reduzi-la sem informar o usuário.
2. Criar inicialmente uma grade livre; obstáculos serão uma opção posterior.
3. Sortear uniformemente A dentro da região inicial delimitada. Calcular
   `Dmax(A)` e enumerar destinos B cuja distância esteja na faixa de 60% a 100%.
   Em grade livre, usar distância Manhattan.
4. Sortear uniformemente B entre os candidatos elegíveis usando a semente.
   Enumerar candidatos evita laços de tentativas aleatórias sem limite.
5. Registrar A, B, orientação, modalidade, semente, distância mínima entre
   os pontos e alcance máximo a partir de A junto do cenário.

Para mapas com obstáculos, usar busca em largura (BFS) para medir o menor
caminho, determinar o alcance máximo a partir de A e descartar destinos
desconectados. Se A não possuir outra célula alcançável, informar que o mapa
é inviável para essa origem, sem manter um sorteio indefinido.
Nessa versão, caminhos com 15 ou
mais células numa grade 8 por 8 podem existir devido aos desvios, mas a
existência deve ser verificada no mapa gerado. A faixa deve usar as distâncias
reais medidas pela BFS a partir da origem.
Para grades grandes, substituir enumeração completa por uma estratégia
limitada com verificação de viabilidade e mensagem de falha.

## Interface prevista

Campos de linhas e colunas, modalidade, proporção/distância e semente;
ação Gerar cenário; grade com A e B destacados e robô orientado; painel
mostrando distância mínima, posição e distância efetivamente percorrida.
O gerador pertence à configuração da simulação e preserva a sintaxe BD-1.
Um caminho calculado para validar a distância não executa automaticamente
a missão: o programa do aluno continua responsável pelos comandos do robô.
