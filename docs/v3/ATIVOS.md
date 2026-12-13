# Procedência dos recursos da Orla

O [catálogo técnico](../../unreal/Art/orla.json) lista cada FBX, dimensões em centímetros, número de triângulos, SHA-256, encaixes de materiais, parâmetros físicos de superfície e 92 posições de cenário. O [inventário completo](ARTE.sha256) inclui ainda áudio e texturas. [Créditos e avisos de terceiros](../../licenses/ART.txt).

| Arquivos | Autor e origem | Licença, permissões e alterações |
|---|---|---|
| GT, GTDoorL, GTDoorR, GTSteer, GTWheel | Car Concept, © 2024 Darmstadt Graphics Group GmbH e Eric Chadwick. [Modelo e histórico](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/CarConcept) baseado em Free Concept Car 004 de Unity Fan. [Ficha original](../../assets/source/CarConcept.md) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Adaptação e redistribuição com atribuição, indicação das mudanças e link da licença. Foram excluídos emblemas, placas e mapas originais. Alterados escala, orientação, materiais, UVs, pivôs e peças móveis. As variantes compartilham a carroceria. Sem endosso dos autores ou marcas. Manter os créditos nas distribuições. |
| Viajante | [MakeHuman hm08](https://github.com/makehumancommunity/makehuman/tree/master/makehuman/data), base.obj, default.mhskel e default_weights.mhw. Data Collection AB, Joel Palmius e Jonas Hauquier. [Arquivos de entrada](../../assets/source/) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Adaptação e redistribuição permitidas. Malha vestida, acessórios, cabelo, olhos, ajuste de proporções, quatro influências máximas por vértice, 163 ossos e uma sequência de movimentos autorais. Não foi usado MetaHuman ou Mixamo. |
| Venice Sunset 1K | [Poly Haven](https://polyhaven.com/a/venice_sunset), [cópia disponibilizada por drei](https://github.com/pmndrs/drei-assets/blob/master/hdri/venice_sunset_1k.hdr) | CC0. Iluminação de inspeção no Blender. O projeto da Unreal usa atmosfera e luzes próprias. |
| Uno, UnoWheel, UnoDoorL, UnoDoorR, UnoSteer, Risco | VERO CITY, [modelagem](../../unreal/Tools/automotive.py) e [marcas de contato](../../unreal/Tools/coast.py) | Produção do projeto. Modelo interpretativo do hatch solicitado, sem CAD oficial. Carroceria por seções, banda de rodagem, peças móveis, painel, bancos, rack e escada. Não há licença de marca ou afiliação com fabricante. |
| Avenida, Banco, Coqueiro, Loja, Mirante, Oficina, Poste, Solar, Zebra | VERO CITY, [gerador de cenário](../../unreal/Tools/coast.py) e [ferramentas de malha](../../unreal/Tools/atelier.py) | Produção do projeto. Letreiros convertidos em contornos no Blender. Sem arquivo de fonte novo distribuído. |
| grain, stone, timber, weave, Motor | VERO CITY, [gerador de superfícies e áudio](../../unreal/Tools/surfaces.py) | Produção do projeto. Oito PNG 512² gerados matematicamente e um loop sintetizado mono de dois segundos a 44,1 kHz. Sufixo N indica normal tangente. M codifica variação de albedo, rugosidade e oclusão nos canais R, G e B. |
| Engine, água, atmosfera, Editor e ferramentas de compilação | [Epic Games](https://www.unrealengine.com/en-US/eula/unreal) | Componentes sujeitos aos termos da Epic. O repositório inclui as declarações e chamadas. Não hospeda o código da engine, SDKs, plugins da Epic ou conteúdo de acesso restrito. |

Para o material próprio, a autorização desta etapa abrange criação, adaptação e publicação no projeto VERO CITY. Não foi definida uma licença aberta adicional para terceiros. Permanecem válidas as licenças originais dos componentes externos. Os dez conceitos visuais foram usados apenas para revisão de composição, proporções, cores e intenção. Nenhuma imagem de referência foi aplicada a uma superfície do jogo.

## Reconstruir os FBX

A importação na UE usa diretamente os arquivos de [Art](../../unreal/Art/). Para regenerá-los, o único insumo externo adicional é o GLB citado acima. Em uma cópia de trabalho, a partir da raiz, execute com Blender 4.3.2 e sua distribuição NumPy.

```sh
mkdir -p build
curl -fLsS https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CarConcept/glTF-Binary/CarConcept.glb -o build/CarConcept.glb
echo 'c272098089d78c5cd9fd9f24ff50ee8acf8d932c55f2d55fc10adb6c8998966b  build/CarConcept.glb' | sha256sum -c -
blender -b -t 4 --python-exit-code 1 -P unreal/Tools/build_art.py
blender -b -t 4 --python-exit-code 1 -P unreal/Tests/reimport.py
python unreal/Tests/check.py
blender -b -t 4 --python-exit-code 1 -P unreal/Tools/proof.py -- street
```

O gerador substitui os arquivos derivados em Art. O exportador inclui metadados variáveis, por isso a verificação usa o catálogo produzido na mesma execução. Para reproduzir uma inspeção, o último argumento aceita `uno`, `gt`, `human`, `street`, `garage` ou `shop`. Os arquivos de inspeção vão para build. O motor da V3 não lê esses JPEGs.
