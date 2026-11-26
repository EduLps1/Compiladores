# Análise semântica em desenvolvimento

Esta etapa reutiliza o lexer Flex, o parser Bison e a AST da versão 0.2.1.
As anotações ficam em `SemanticResult`: tipos de expressões e vínculos com
símbolos são indexados pelo endereço do nó. A AST precisa continuar viva
durante a consulta dessas anotações. A impressão da AST original é preservada.

## Quadro de escopo

| Item | Estado | Comportamento |
| --- | --- | --- |
| Entrada BD-1 | Mantida | Mesma gramática e extensão `.bd1` |
| Flex e Bison | Reutilizados | Testes de regressão mantidos |
| AST anotada | Implementada | Tipo e ID do símbolo nas expressões e referências |
| Tabela de símbolos | Implementada | ID, nome, tipo, escopo, posição e presença de inicializador |
| Escopos | Implementados | Cada bloco, `for` e `switch` possui escopo; busca do mais interno ao externo |
| Tipos e atribuições | Implementados | `int` e `bool` sem conversão implícita |
| Inicialização | A validar manualmente | Não há atribuição automática de zero nem análise de leitura antes de atribuição |
| Retorno da missão | A validar manualmente | Expressão é verificada, mas assinatura e forma de retorno ainda não são aprovadas |
| Geração de C++ | Incluída na próxima etapa | Só deve gerar após fechar as duas regras pendentes |
| Compilação e execução do C++ | Incluídas na próxima etapa | Verificar o programa traduzido e executar o suporte do robô |
| Interface manual de terminal | Implementada | `r2d2-robot`, mapa fixo 10x10 e comandos manuais; ver [guia](terminal-robot.md) |
| Janela gráfica | Posterior | Depende de definição visual e do estado produzido pela execução |

## Tipos e contexto

| Construção | Regra |
| --- | --- |
| `+ - * / %` e negação unária | Operand(os) `int`; resultado `int` |
| `< <= > >=` | Dois `int`; resultado `bool` |
| `== !=` | Dois operandos do mesmo tipo; resultado `bool` |
| `&& || !` | Operand(os) `bool`; resultado `bool` |
| `=` e inicializador explícito | Expressão do mesmo tipo da variável |
| `+= -= *= /= %=` e `++ --` | Variável e operandos inteiros |
| Condições de `if`, `while`, `do` e `for` | `bool`; condição omitida do `for` permanece aceita |
| `move` e `repeat` | Argumento/contagem `int`; limites de valores são uma etapa posterior |
| Sensores | `front_clear()` e `at_goal()` produzem `bool` |
| `switch` | `case` deve corresponder ao tipo do seletor; rótulos e `default` não podem se repetir |
| `break` | Dentro de laço ou `switch` |
| `continue` | Dentro de laço, inclusive quando aninhado em `switch` |

Sombreamento em escopo interno é permitido. Redeclaração no mesmo escopo e
referência antes da declaração são erros. Um `for` não expõe sua variável
de controle ao bloco externo. As seções de um `switch` compartilham seu escopo;
blocos explícitos dentro das seções criam escopos próprios.

Essa é uma análise de nomes, tipos e contexto. Ainda não aprova inicialização
definida, auto referência no inicializador, retorno, divisão por zero,
overflow aritmético ou limites da movimentação.

## Terminal

```sh
./build/r2d2c check examples/semantic-valid.bd1
./build/r2d2c symbols examples/semantic-valid.bd1
./build/r2d2c typed-ast examples/semantic-valid.bd1
./build/r2d2c check examples/semantic-errors.bd1
```

As três operações reutilizam o fluxo léxico e sintático, interrompendo a
análise semântica se uma dessas etapas falhar. Diagnósticos `E001` a `E008`
representam erros semânticos; `P001` e `P002` representam as decisões pendentes.
Código de saída 1 indica erro; 2 indica que as verificações implementadas
passaram, mas a validação completa está pendente. Não usar esse resultado
parcial para autorizar geração de código. `SemanticResult::success()` informa
ausência de erros nas regras implementadas; `complete()` exige também ausência
de pendências. Os comandos sintáticos anteriores conservam seu comportamento.

## Parecer sobre saída e visualização

### Modelo de movimento validado

O usuário confirmou o modelo com orientação em 26/11/2026: `turn_left()` gira
90 graus à esquerda, `turn_right()` gira 90 graus à direita e ambos mantêm a
posição. `move(n)` avança `n` células na orientação atual. Um giro não soma
células ao contador de deslocamento. Dois giros consecutivos de 90 graus
invertem a orientação. Deslocamentos em duas direções exigem mover, girar e
mover novamente. Os comandos existentes e sua sintaxe são preservados.

A posição absoluta e a distância percorrida são informações distintas:
o robô pode começar em A=(3,5) com distância percorrida igual a zero.
O contador da simulação começará em zero; isso não define automaticamente
o valor das variáveis declaradas pelo aluno. A política geral de variáveis
sem inicializador continua pendente. No exemplo `round-trip.bd1`, o contador
do programa usa explicitamente `int passos = 0;` e atribuições após movimentos.

As modalidades previstas são somente ida (A até B) e ida e volta (A até B,
depois A). O retorno físico usa movimentos e giros. A instrução `return`
controla a execução do programa e sua regra de linguagem continua pendente.
Coleta/entrega de pacote é um objetivo futuro da simulação, sem palavra-chave
adicionada nesta etapa.

Para revisão manual, o exemplo `round-trip.bd1` supõe orientação inicial sul,
linhas crescentes para o sul, colunas crescentes para o leste e caminho livre:

| Comando | Posição esperada | Orientação | Células percorridas |
| --- | --- | --- | --- |
| Início | (3,5), A | Sul | 0 |
| `move(9)` | (12,5) | Sul | 9 |
| `turn_left()` | (12,5) | Leste | 9 |
| `move(2)` | (12,7), B | Leste | 11 |
| `turn_right()` duas vezes | (12,7) | Oeste | 11 |
| `move(2)` | (12,5) | Oeste | 13 |
| `turn_right()` | (12,5) | Norte | 13 |
| `move(9)` | (3,5), A | Norte | 22 |

Esta tabela é uma previsão manual para validar o cenário do arquivo BD-1.
A implementação do compilador verifica sintaxe, tipos e ordem dos comandos
na AST; ainda não executa esse arquivo. O executável separado `r2d2-robot`
já permite mover o robô, calcular coordenadas e confirmar chegada por comandos
manuais em um cenário sorteado 10x10. A orientação inicial acima
pertence ao exemplo, não fixa a orientação de todos os cenários futuros.

Recomenda-se manter o `.cpp` gerado como artefato principal, conforme o
planejamento existente. A compilação desse arquivo verifica se a tradução
produz C++ válido. Sua execução permite testar o comportamento traduzido.
A interface gráfica poderá consumir os estados/eventos da execução do robô:
ela complementa a demonstração, mas sozinha não verifica o C++ produzido.
Não é necessário criar outro interpretador de AST para esta proposta.

Antes da geração, decidir manualmente:

1. Variáveis sem inicializador: exigir atribuição antes da leitura, exigir
   inicializador na declaração ou definir valores automáticos?
2. Missão: permitir apenas `return;`, apenas retorno inteiro, ou ambos com
   significado explícito? A gramática atual reconhece ambas as formas.

O modelo atual de AST mantém nome/tipo/operador em strings do parser. A etapa
semântica decodifica esses campos num único módulo, preservando a regressão.
Uma evolução pode estruturar esses campos antes da geração de código.

## Verificação desta etapa

Em 26/11/2026, a compilação local em Windows foi executada com GCC 16.2.0,
Flex 2.6.4 e Bison 3.8.2, em configuração Debug com CMake e Ninja.
O CTest passou nos 10 testes: os 8 anteriores e os novos `semantic_unit`
e `cli_semantic`. Estes verificam tipos, vinculação de nomes, sombreamento,
isolamento do `for`, contexto de controle, rótulos do `switch`, impressão das
tabelas e da árvore anotada, pendências e bloqueio por erro léxico/sintático.
As ferramentas portáteis ficam em `../.tools`, fora do repositório; não são
dependências versionadas. O executável local está em `build/r2d2c.exe`.
