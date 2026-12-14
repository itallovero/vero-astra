# Maré Alta · VERO CITY 1.2.0

[Jogar Web](https://itallovero.github.io/vero-astra/play/) · [Vídeo de 18 segundos](../../site/demo.mp4) · [Versões Windows e Web](https://github.com/itallovero/vero-astra/releases/tag/v1.2.0) · [Projeto UE 5.5](../../unreal)

## Comparação na avenida

Os dois quadros vêm do mesmo ponto inicial. O trânsito, a passada dos pedestres e a iluminação variam. As novas capturas usam o executável de referência em Linux, perfil 3, 1600 × 900. A Web reduz texturas e geometria. O vídeo é uma sequência de entradas programadas renderizada a 24 quadros por segundo, com cortes entre os locais. A duração não mede a taxa de quadros de um computador real.

| Orla Tropical 1.1.0 | Maré Alta 1.2.0 |
| --- | --- |
| ![Avenida anterior](antes/orla.webp) | ![Avenida atual](../../site/orla.webp) |
| ![Interior anterior](antes/inside.webp) | ![Interior atual](../../site/inside.webp) |

![Quatro integrantes do elenco, posicionados pelo teste de malha e pose](../../site/cast.webp)

A foto de grupo foi feita com `--shot cast`, que põe quatro modelos lado a lado. Em jogo, cada um segue seu trajeto. A caminhada usa cinemática inversa de dois segmentos, com um esqueleto de 15 juntas para cada corpo. Perto do jogador o jogo mantém as malhas completas. Nas outras distâncias, duas simplificações preservam os materiais, com cerca de 3.900 e 1.100 triângulos. Ainda há repetição de figurantes, mãos rígidas e possibilidade de deslizamento dos pés em curvas. Não há captura de movimento ou simulação de tecido.

Na avenida, cinco conjuntos de mapas dão relevo, cor e rugosidade a asfalto, concreto, reboco, piso e madeira. As reflexões combinam panorama, imagem espelhada e uma projeção aproximada das janelas de hotéis. A geometria dos veículos secundários e o horizonte permanecem simplificados.

## Última barca

![Entrega à tripulação](../../site/barca.webp)

Em **M**, escolha **Última barca** e pressione Enter. Caminhe até o primeiro balcão à direita, siga ao norte até o segundo e dobre à direita no píer. Em cada ponto, aproxime-se a pé e pressione **E**. A tripulação paga $1.200 pela entrega em até 85 segundos. Acompanhe no radar o ponto dourado. Para abandonar, escolha **Cancelar contrato** no mapa.

## Verificação reproduzível

Com as [dependências da compilação](../../README.md) e uma janela OpenGL disponível, execute na raiz

```sh
make -j2 linux web windows
build/city --test
build/city --percurso
build/city --shot orla
build/city --shot barca
python unreal/Tests/check.py
blender -b -t 4 --python-exit-code 1 -P unreal/Tests/reimport.py
g++ -std=c++20 -Wall -Wextra -Werror unreal/Tests/simulation.cpp -o build/rules
build/rules
```

A bateria C++ passou nas 59 verificações em Linux e no executável Win64 sob Wine. O teste de percurso seleciona a missão pelo menu e move o jogador desde a posição inicial com corrida, colisões e tráfego ativos. Com a direção corrigida automaticamente a cada passo, atingiu os três pontos em 2,11, 13,40 e 25,03 segundos simulados e recebeu o valor certo. Também foram testadas a ordem, a proibição de entregar no carro, o vencimento do prazo e a preservação do saldo.

No Chromium com SwiftShader, passaram os testes locais de página a 1440 e 390 px, vídeo, comparação, condução, persistência, versão offline, ações a pé, moto, natação, compra nos seis estabelecimentos e lanche no quiosque. O ambiente usa CPU para renderizar. Nenhum desses testes mede o desempenho numa RTX 4060. No jogo, **B** abre a medição de desempenho da própria máquina.

## Projeto Desktop em Unreal

O [gerador da cena](../../unreal/Content/Python/build_orla.py) importa sete malhas com 163 ossos e cinco intervalos de animação por modelo, dois quiosques e um trapiche. O conjunto adicional contém 26 texturas de personagens e 15 mapas de superfície. A rota do contrato usa as coordenadas do nível menor da Unreal. **M** inicia ou cancela e **E** interage. A entrega da oficina continua independente.

A reimportação independente dos 31 FBX no Blender 4.3.2 confirmou 746.601 triângulos, coordenadas UV, normais, pesos, ossos e movimento. O projeto contém também o primeiro personagem, preservado para compatibilidade. As regras da missão e da física foram compiladas separadamente. Este ambiente não tem Unreal Editor 5.5, UnrealBuildTool nem o SDK do Windows para a Unreal. Faltam importação dentro da engine, compilação, empacotamento e verificação do resultado e do desempenho no Windows. O download de compatibilidade usa OpenGL e não contém Unreal.

### Contato dos pés na revisão do projeto UE5

Após publicar a 1.2.0, ajustamos a animação nos sete FBX em desenvolvimento na branch principal. No primeiro teste o apoio dos pés ficava acima do solo na passada. O exportador agora mede a menor altura dos vértices do calçado deformado a cada quadro. Aplica a compensação na raiz do esqueleto e preserva as fases aéreas da corrida e a pose de motorista. Na [verificação do arquivo reimportado](reimport.txt), as 210 amostras de caminhada (30 por integrante) ficaram a 2,5 mm do piso de referência. Esse teste mede a altura em piso plano. Deslizamento lateral e adaptação a degraus dentro da Unreal ainda precisam de avaliação na engine.

![Inspeção de malha, roupa e contato com o piso no Blender](elenco-blender.jpg)

Imagem de diagnóstico feita com Blender Cycles, iluminação de estúdio e o mesmo instante de caminhada nos sete FBX. Para repetir use `blender -b -t 4 --python-exit-code 1 -P unreal/Tools/inspect_cast.py`. O resultado é salvo em `build/inspecao.jpg`. Essa revisão do projeto UE5 não altera os downloads da linha de compatibilidade.

## Publicação e desempenho

A [compilação de distribuição](https://github.com/itallovero/vero-astra/actions/runs/49192298481) verificou os arquivos, a Web, o instalador e os testes no Windows Server 2022. A página foi [implantada no Pages](https://github.com/itallovero/vero-astra/actions/runs/49192649807). O [teste externo](https://github.com/itallovero/vero-astra/actions/runs/49192626483) conferiu o arquivo de modelos servido pelo site, dirigiu no jogo público, salvou o progresso, verificou a galeria e baixou os quatro arquivos da release. Os três pacotes passaram na conferência de SHA-256 e os dois ZIPs passaram na verificação de integridade. A [verificação independente do projeto UE5](https://github.com/itallovero/vero-astra/actions/runs/49192819795) compila as regras em MSVC e confere o script de automação. O teste `tests/mare.py` carrega o HTML extraído do ZIP Web em um perfil Chromium offline, inicia o quinto contrato e confere a gravação. O acesso direto por `file://` é bloqueado pelo administrador no ambiente de teste, então o navegador recebeu os bytes do arquivo em uma rota local interceptada.

Em [duas séries de oito cenas no navegador](benchmark-web.txt), a renderização por CPU com SwiftShader nesta sessão ficou entre 2,0 e 3,3 FPS em 537 × 302 e entre 0,2 e 0,5 FPS em 960 × 540 no perfil mais pesado. É impraticável jogar nesse modo sem aceleração gráfica. Houve de quatro a onze quadros por cena. A amostra não permite estimar percentis com precisão. A linha de cada cena informa FPS médio, FPS instantâneo do quadro mais lento, FPS médio do 1% mais lento, tempo médio em ms, número de quadros e resolução interna. O executável Windows sob Wine também completou o percurso da missão e gerou uma captura da avenida.

## Fontes de arte

Os arquivos preparados estão no repositório. Para regenerá-los, use Python com NumPy, Pillow e meshoptimizer 0.2.30a0, curl, e Blender 4.3.2 com NumPy. A partir da raiz, execute

```sh
python tools/mare.py
python tools/distancia.py
blender -b -t 4 --python-exit-code 1 -P unreal/Tools/mare.py
blender -b -t 4 --python-exit-code 1 -P unreal/Tools/porto.py
```

O gerador verifica as origens com [SHA-256](../../assets/mare.sha256). O Blender grava metadados próprios nos FBX. Verifique o manifesto da nova exportação e rode novamente a reimportação. Consulte os [créditos e licenças](../../licenses/ART.txt). Para recuperar a [versão anterior](https://github.com/itallovero/vero-astra/releases/tag/v1.1.0), use a tag v1.1.0. O código imediatamente anterior ao trabalho desta etapa está em `0995474`.
