# Revisão visual · Orla do Sol

**Todas as imagens V3 desta página são renders offline do Blender 4.3.2 / Cycles a partir dos FBX reimportados.** Servem para inspecionar volumes, poses e encaixes. A iluminação de estúdio, o HDRI, o piso de inspeção e os materiais de prévia do Blender não comprovam o desempenho ou o aspecto final dos shaders da Unreal.

Para comparar com a versão anterior, a V2 tem [captura a pé no navegador](../testes/walking.jpg), [cabine Web](../testes/cockpit-web.jpg), [cabine no executável instalado](../testes/windows-cockpit.webp) e [vídeo do motor da V2](../../site/demo.mp4). As cenas anteriores e os renders offline não formam um par de capturas de gameplay equivalente.

![Orla no Blender](blender/street.jpg)

## Revisões de geometria

| Inspeção | Primeira passagem | Revisão | Defeito observado e mudança |
|---|---|---|---|
| Uno | [Vista inicial](blender/uno-inicial.jpg) | [Vista revisada](blender/uno.jpg) | A lateral continuava atrás da porta móvel e a dianteira tinha grandes áreas brancas contínuas. Foi aberto o vão e foram adicionadas molduras, friso e acabamento inferior. Ainda faltam detalhes na tampa traseira e no painel. |
| Protagonista | [Vista inicial](blender/human-inicial.jpg) | [Vista revisada](blender/human.jpg) | A seleção de faces do cabelo cobria a boca e havia descontinuidades na cintura. Foram alterados barba, sobrancelhas, mechas e bainha. O rosto segue rígido e a gola, o cós e os punhos precisam de ajuste. |
| Avenida | [Vista inicial](blender/street-inicial.jpg) | [Vista revisada](blender/street.jpg) | Havia uma lacuna de massa urbana além das lojas. A revisão inclui edifícios com brises e varandas, árvores e mudança de câmera. Ainda há repetição nas fachadas e no calçamento. |
| GT | Erro de unidades detectado nas dimensões | [Modelo revisado](blender/gt.jpg) | A carroceria tinha mais de 435 metros na exportação inicial. A revisão mede aproximadamente 4,36 metros. A roda dianteira importada vinha com esterçamento embutido. A roda de referência passou a ser a traseira, alinhada. |
| Lojas | Oito triângulos quase nulos na concessionária | [Concessionária](blender/shop.jpg) e [oficina](blender/garage.jpg) | As faces colineares dos letreiros foram filtradas antes da exportação. Nenhum triângulo abaixo de 10⁻¹¹ unidades quadradas locais na reimportação. Os expositores ganharam veículos. A iluminação ainda exige validação na UE. |

![Uno de escada vermelha no Blender](blender/uno.jpg)

![GT laranja no Blender](blender/gt.jpg)

![Concessionária no Blender](blender/shop.jpg)

![Oficina no Blender](blender/garage.jpg)

## Matriz obrigatória da V3

As dez [referências do experimento](../experimento/REFERENCIAS.md) orientaram a revisão. Todos os critérios ficam **sem nota** até haver evidência da versão em execução. A ausência de uma medição não equivale a uma pontuação zero.

| Critério | Peso | Referências | Evidência que falta na UE |
|---|---:|---|---|
| Veículos | 15 | 01, 02, 03 | Portas, rodas, cockpit, condução, colisão lateral, persistência das marcas e dano do vidro |
| Personagens | 15 | 04, 05 | Rosto em close, roupa, marcha, mãos, diversidade e contato com bancos |
| Cidade | 15 | 07, 09, 10 | Travessia contínua, fachadas, densidade, circulação e escala dos interiores |
| Iluminação | 15 | 07, 08, 09 | Exposição ao entrar e sair, sombras, luz de fim de tarde, noite e nuvens |
| Materiais | 10 | 01, 02, 03, 10 | Reflexos em movimento, rugosidade, normais, vidro e pavimento seco e molhado |
| Água e vegetação | 10 | 07, 08 | Horizonte, encontro das ondas com a praia, vento e distância de corte |
| Animações | 10 | 04, 05, 06, 08 | Vídeo de transições, entrada e saída, apoio dos pés e ações do personagem |
| Interface | 5 | 06, 08, 09, 10 | Menus utilizáveis, contraste e leitura em resoluções diferentes |
| Consistência | 5 | 01 a 10 | Câmeras, transições, distâncias, jogo em movimento e repetição da mesma rota |

O modo de captura registra oito vistas. A inspeção manual ainda precisa incluir colisões, animações, ocupação dos bancos e interação com a interface. A revisão só poderá ser encerrada após correções e novas capturas equivalentes.
