# Robô manual no terminal

O executável `r2d2-robot` implementa uma missão de ida, controlada pelo usuário.
O mapa é fixo em 10 por 10, livre de obstáculos. As coordenadas começam em 1;
linhas crescem para o sul e colunas para o leste.

```powershell
.\build\r2d2-robot.exe
# Para repetir um cenário na mesma implementação:
.\build\r2d2-robot.exe --seed 42
# Alternativa no Windows:
.\scripts\start-robot.ps1 -Seed 42
```

Em Linux, usar `./build/r2d2-robot [--seed 42]` após compilar com CMake.

## Cenário e interface

A origem é sorteada uniformemente entre as primeiras 3 linhas e 3 colunas.
O destino é sorteado entre células cuja distância Manhattan da origem está
entre `ceil(0.6 * Dmax(A))` e `Dmax(A)`. O alcance máximo é calculado a partir
de A, não do diâmetro global. A semente é exibida para reprodução na mesma
implementação de biblioteca C++; versões/plataformas com distribuições
aleatórias diferentes podem gerar outro cenário para a mesma semente.

| Símbolo | Significado |
| --- | --- |
| `R` | Posição atual do robô; começa na origem |
| `X` | Destino da missão |
| `A` | Origem, visível quando o robô sai dela |
| `.` | Célula livre |

A orientação inicial é sul. O painel mostra a orientação atual com seta,
posição, distância percorrida, destino e distância mínima da missão.
Giros não alteram posição nem distância. A distância começa em zero,
independentemente das coordenadas sorteadas.

## Comandos

Digite um comando por linha e pressione Enter. O ponto e vírgula é opcional.

| Comando | Ação |
| --- | --- |
| `move(3)` | Avança até 3 células na orientação atual |
| `turn_left()` | Gira 90 graus à esquerda no mesmo lugar |
| `turn_right()` | Gira 90 graus à direita no mesmo lugar |
| `front_clear()` | Informa se a próxima célula está dentro do mapa |
| `at_goal()` | Informa se a posição atual é o destino |
| `mapa` | Redesenha o estado atual |
| `ajuda` | Mostra os comandos |
| `sair` ou `stop()` | Encerra sem concluir a missão |

`move` aceita um inteiro literal não negativo, incluindo zero. Variáveis,
expressões aritméticas e blocos de programa não são executados neste modo.
Os comandos de ação passam pelo lexer Flex e parser Bison já existentes.
Somente uma ação permitida é executada por linha, após validar a entrada.
Erros não alteram o estado e permitem tentar outro comando.

Um movimento cujo comprimento solicitado ultrapasse a borda é rejeitado
integralmente. Para movimentos dentro do mapa, o robô avança célula por célula
e encerra a missão assim que chega a X, mesmo que restassem passos no comando.
A última grade mostra R sobre a célula de destino e uma mensagem de sucesso.
Retorno do processo: 0 por chegada, 2 por cancelamento/EOF, 64 por argumentos
de inicialização inválidos.

## Limites desta entrega

Esta interface executa comandos manuais e o estado do robô de verdade.
Não é a execução de um arquivo C++ gerado pelo compilador. As regras pendentes
de inicialização e `return` da linguagem permanecem separadas deste modo.
Ida e volta, obstáculos, coleta de pacote, dimensões configuráveis e janela
gráfica são evoluções posteriores. Não há cálculo automático do trajeto.

Os testes do robô verificam 1.000 sementes contra as restrições do cenário,
giros, movimento, limites, sensores, entradas inválidas, cancelamento e
sessões completas de chegada usando o front-end existente.
