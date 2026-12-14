# Orla do Sol · revisão para Unreal Engine 5.9

[Como iniciar no Windows](../../LEIA-ME-UE59.txt) · [Projeto C++ e controles](../../unreal/README.md) · [Créditos da arte](../../licenses/ART.txt)

> **Atualização de 14/12/2026** — A [3.1.0-dev](3.1.0-dev.md) passou pelo teste local de oito cenas na Unreal. Esta página registra a inspeção anterior no Blender e as pendências daquela revisão.

## Inspeção visual

As duas imagens abaixo são renderizações de inspeção do **Blender 4.3.2 com Cycles**. O script reimporta os modelos FBX de produção e posiciona o cenário pelas coordenadas dos manifestos. A câmera, os materiais de inspeção, o plano d’água, o sol e o panorama HDR pertencem ao Blender. As imagens não mostram o resultado da iluminação Lumen, do oceano da Unreal ou do jogo em execução.

![Avenida, hotel, personagem e Uno durante a inspeção no Blender](orla.jpg)

O calçadão acompanha as 17 seções da avenida. Uma via paralela e duas curvas de raio de 31 metros fecham o percurso. O eixo central mede cerca de 535 metros. As duas direções do trânsito usam raios diferentes. O cenário distante é decorativo.

![Inspeção no Blender da roda-gigante vista da praia ao pôr do sol](roda.jpg)

O eixo da roda está a 13,35 m. Cada cabine segue um dos 16 pontos de suspensão e mantém o piso horizontal pelo código da Unreal. A tecla **V** no final do píer alterna uma câmera panorâmica no alto da roda. É uma vista fixa com rotação livre pelo mouse. O personagem permanece no píer.

## O que foi conferido

- O Blender reimportou 40 FBX, com 822.033 triângulos somados uma vez por arquivo. A contagem em tela depende das instâncias, da câmera, dos materiais e da renderização na Unreal.
- Os testes isolados de C++ cobrem as forças dos pneus, a economia, a rota de entrega, o trajeto das duas faixas, o movimento de pedestres e o ciclo de luz. O teste de rotas integra direções calculadas em CPU. A execução dos carros em Chaos continua pendente.
- O [teste no Windows](https://github.com/itallovero/vero-astra/actions/workflows/orla-check.yml) verifica as regras isoladas com MSVC, arquivos, SDK, sintaxe PowerShell e o retorno de erro dos cinco atalhos sem a engine.
- É preciso abrir o projeto na instalação local para verificar UnrealBuildTool, a API Python da versão instalada, importação, colisões, tempo de quadro, memória e empacotamento Win64. Não há medição de FPS disponível ainda.

## Reprodução da inspeção

Na raiz do repositório, o seguinte procedimento usa os arquivos FBX já distribuídos. Os dois últimos comandos geram imagens na pasta `build`.

```sh
python -X utf8 unreal/Tests/check.py
python -X utf8 unreal/Tests/test_launcher.py
blender -b -t 4 --python-exit-code 1 -P unreal/Tests/reimport.py
blender -b -t 8 --python-exit-code 1 -P unreal/Tools/proof.py -- orla
blender -b -t 8 --python-exit-code 1 -P unreal/Tools/proof.py -- roda
```

O gerador de geometria [sol.py](../../unreal/Tools/sol.py) escreve os nove FBX da nova área e o manifesto em `unreal/Art/Sol`. A revisão anterior para UE 5.5 fica acessível em [59c1974](https://github.com/itallovero/vero-astra/tree/59c19749f2f3f1fd415351803d131264423acfbd/unreal).
