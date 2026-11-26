# Game e console lateral

A interface local possui dois quadros: game à esquerda e console à direita.
A configuração aparece dentro do game antes de iniciar. Os indicadores de
posição, orientação, distância percorrida e distância mínima ficam em coluna
na lateral esquerda do game. A consulta `orientation()` também informa a
orientação pelo motor C++.

## Preparação pelo console

Digite um comando por linha:

```text
lines(10)
columns(10)
seed(42)
create()
start()
```

Também são aceitos `lines = 10`, `columns = 10` e `create(3,3)`.
Dimensões devem estar entre 3 e 30; semente, entre 0 e 4294967295.
Alterar um campo exige gerar novamente antes de iniciar, evitando que a
missão use dimensões diferentes das exibidas nos campos.

Esses comandos de preparação controlam a interface. Não são novas produções
da linguagem BD-1 para arquivos `.bd1`. Os movimentos continuam usando o
front-end Flex/Bison existente e o motor C++.

## Missão e assistente

`start()` aproxima a câmera do piso e esconde a configuração. O BD-1 recolhe
o corpo e passa a aparecer somente como cabeça no canto superior direito
do console. A cabeça usa um recorte visual por CSS do mesmo PNG transparente;
o arquivo original não é modificado.

As mensagens do BD-1 mudam conforme configuração, início, movimento, giro,
consulta de sensor, erro, encerramento e chegada. `ajuda` explica os comandos
da etapa. `new()` volta à criação e reinicia o cenário com os campos atuais;
`seed(...)` permite mudar o sorteio. A orientação visual usa temporariamente
R e setas; o modelo definitivo do robô no mapa ainda será fornecido.

## Execução local

Após compilar com CMake:

```sh
python interface/server.py
```

Abrir `http://127.0.0.1:8765/interface/`. O servidor escuta apenas em loopback
e invoca `build/r2d2-robot-api` (no Windows, `.exe`).

## Verificação em 26/11/2026

Os 12 testes CTest passaram, incluindo a consulta de orientação e a integração
HTTP com o motor C++. No Chrome, foi conferida a criação de 3x3 via `lines`,
`columns` e `create`, seguida de `start()`, `orientation()`, giros, deslocamento
e conclusão da missão; o BD-1 exibiu a mensagem de chegada. Também foi
conferido `new()` e a criação de 30x30, com 900 células. O layout e a cabeça
do assistente foram inspecionados visualmente em ambas as etapas.
