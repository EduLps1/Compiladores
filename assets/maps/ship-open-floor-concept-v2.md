# Nave com piso aberto — conceito v2

Gerado com ImageGen em 26/11/2026. Arquivo: `ship-open-floor-concept-v2.png`.
Derivado do conceito v1 e do recorte fornecido pelo usuário; referência original
creditada a Czepeku Sci-Fi no registro da v1.

## Alteração visual

Paredes internas e divisões centrais removidas, mantendo o chão contínuo e
a estrutura nas extremidades. A v1 permanece preservada para comparação.
O interior comportará a área de jogo com grade lógica independente da
textura: cada ladrilho desenhado não precisa equivaler a uma célula.

## Sequência prevista da interface

1. Exibir a nave inteira.
2. Aproximar a câmera da área livre do piso.
3. Exibir a grade da missão e as posições inicial e final.
4. Apresentar o console manual e o robô, cujo modelo o usuário ainda enviará.

Esta entrega revisa a arte; a câmera e a interface gráfica ainda não estão
implementadas. O terminal existente continua com mapa lógico fixo 10x10.
Outras dimensões pertencem à configuração futura, sem redimensionar os
pixels da nave para representar cada célula individualmente.

## Prompt usado

Use case: precise-object-edit / pixel-art game environment. Edit target: Image 1, the full red and ivory pixel-art spaceship. Image 2 is a supporting crop identifying the interior red structural partitions that must be removed, NOT an object to insert. User correction: there must be NO central room outline, NO interior wall islands, NO central partitions, NO internal corridor loop. The entire main interior becomes ONE broad empty uninterrupted ivory metal tiled floor, bounded ONLY by the outer perimeter walls of the spaceship. Replace ALL red wall structures between the outer left and right floor edges with matching continuous pale tiled floor, including the octagonal center room borders and the crossbars above and below it. The former center room and the side aisles must merge into a single large open bay. Preserve the beautiful existing pale gray/ivory square floor tile material and subtle pixel texture across the new continuous surface. Keep the full ship exterior silhouette, narrow upper bow, red/silver/graphite peripheral hull, side armor protrusions, lower thrusters and perimeter detailing from image 1. Main bay should be as wide as possible and have one clean expansive surface, readable as a rectangle within the hull for later arbitrary gameplay-grid overlay. No geometry or columns may intrude in its middle. Cyan floor stripes may survive ONLY near the outer perimeter, never as a central corridor boundary. Recessed amber and cyan lights, vents and hazard accents stay embedded ONLY in the outer wall. Preserve true crisp 16-bit pixel art, consistent hard pixel edges, strictly orthographic overhead view, centered full ship on black background, portrait framing with modest margins. This is the SECOND concept model for a robot-programming educational game. Later the interface will show the entire ship and zoom into this open floor, so the main floor must be visually calm and unobstructed; no fixed numbered grid, no robot, no destination markers, no HUD or text yet. No furniture, no props, no central red shapes, no interior fences, no dividers, no cutaway diagrams, no perspective view, no captions. Critical edit: create one continuous EMPTY FLOOR where all central red walls used to be; preserve the exterior ship and pixel floor aesthetic.
