# Arte e reconstrução da Orla do Sol

A segunda intervenção do VERO LABS está registrada em [FASE2.txt](experimento/FASE2.txt). A [especificação](experimento/PROMPT.md) e o [catálogo](experimento/CATALOGO.csv) do segundo pacote vieram com uma captura de referência. O pacote não continha os modelos 3D. As imagens conceituais do experimento ficam fora do jogo. Seus [nomes](experimento/REFERENCIAS.md) e [SHA-256](experimento/SHA256SUMS) permitem conferir os originais.

## Comparação visual

As imagens da esquerda são da primeira implementação. À direita está a reconstrução, a partir das mesmas configurações iniciais de posição, ângulo, horário e lente. A captura acontece no décimo quadro em 1600 × 900 no perfil Ultra do motor nativo, executado em Linux com Mesa. O avanço durante esses quadros varia com o tempo de renderização. Isso desloca os carros, os pedestres e o relógio. A galeria do site permite comparar quatro pares arrastando uma divisória.

![Avenida, loja, esportivo e píer antes e depois](comparacao.jpg)

| Cena | Antes | Depois | O que conferir |
|---|---|---|---|
| Avenida | [A](antes/orla.webp) | [B](../site/orla.webp) | Cotovelos, pernas, mochila, lanternas e vegetação costeira |
| Concessionária | [A](antes/inside.webp) | [B](../site/inside.webp) | Silhueta do GT, iluminação do teto, revestimento, balcão e área de espera |
| Direção | [A](antes/drive.webp) | [B](../site/drive.webp) | Traseira do GT, arcos das rodas, pavimento e horizonte |
| Orla | [A](antes/pier.webp) | [B](../site/pier.webp) | Folhas, espuma, marina, nuvens e reflexos |
| Uno | [A](antes/front.webp) | [B](../site/front.webp) | Pneus, recortes dos painéis e iluminação |
| Cabine | [A](antes/cockpit.webp) | [B](../site/cockpit.webp) | Visibilidade e alterações da rua com painel preservado |
| Noite | [A](antes/rain.webp) | [B](../site/rain.webp) | Reflexos, fachada, Lua e chuva |

A linha de base foi guardada em `0ae7888`. O primeiro ciclo na branch `orla` concentrou-se na avenida, no píer e na loja. A inspeção de cenas equivalentes mostrou melhora nas silhuetas e na leitura do horizonte, mas também lanternas duplicadas, letreiro encoberto e parte de um prédio do panorama projetada nas nuvens. A correção foi incluída no primeiro ciclo, assim como a revisão dos pivôs espelhados. A expansão seguinte introduziu tráfego costeiro, terminal, frota, passagens e marina. As vistas [de nado](../site/swim.webp), [do banco](../site/bench.webp), [da moto](../site/moto.webp), [do equipamento](../site/pulse.webp), [da via](../site/bridge.webp) e [da marina](../site/marina.webp) são cenas novas, sem par anterior.

## Registro dos recursos

O arquivo [SHA256SUMS](../assets/SHA256SUMS) identifica individualmente os originais em `assets/source`, cada derivado em `assets/packed` e os dois arquivos de fonte. Os [créditos redistribuídos](../licenses/ART.txt) acompanham os pacotes. CC0 permite copiar, modificar e redistribuir. CC BY 4.0 permite adaptar e redistribuir com crédito, link de licença e indicação de alterações.

| Obra e arquivo | Autoria e origem | Licença e uso |
|---|---|---|
| MakeHuman hm08, `base.obj` | Data Collection AB, Joel Palmius e Jonas Hauquier, 2020. [OBJ](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj) | CC0 explícita no cabeçalho. Corpo-base e volumes de roupa |
| `default.mhskel`, `default_weights.mhw` | Mesmos autores, 2020 e 2021. [Esqueleto](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/rigs/default.mhskel) e [pesos](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/rigs/default_weights.mhw) | CC0 nos metadados. Pivôs e pesos remodelados |
| Car Concept, GLB | [Khronos glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/CarConcept), © 2024 Darmstadt Graphics Group GmbH, Eric Chadwick. Obra-base CC0 de Unity Fan | [CC BY 4.0](../licenses/CC-BY-4.0.txt). Esportivos. [Declaração original](../assets/source/CarConcept.md). Excluídos emblemas e texturas com marcas. O GLB integral fica fora do repositório |
| `venice_sunset_1k.hdr` | [Venice Sunset, Poly Haven](https://polyhaven.com/a/venice_sunset). [Arquivo obtido via drei-assets](https://github.com/pmndrs/drei-assets/blob/master/hdri/venice_sunset_1k.hdr) | [CC0](https://polyhaven.com/license). Luz de ambiente e amostragem do céu e reflexos, convertida para RGBM |
| Open Sans Bold, TTF | Google, 2010–2011. [Pacote Debian](https://packages.debian.org/fonts-open-sans) | [Apache 2.0](../licenses/OpenSans.txt). Atlas do HUD rasterizado pelo Pillow |
| Barlow Condensed Black Italic, WOFF2 | [The Barlow Project Authors](https://github.com/jpt/barlow) | [SIL OFL 1.1](../licenses/BARLOW.txt). Títulos da página |
| Demais formas, sons e movimentos | Gerados pelo código do projeto. [Mundo](../src/world.hpp), [veículos](../src/vehicles.hpp), [costa](../src/coast.hpp), [personagens](../src/people.hpp), [materiais](../src/shaders.hpp) e [áudio](../src/main.cpp) | Sem amostras comerciais ou clipes externos. Os nomes de veículos identificam referências de design, sem afiliação oficial |

Os sites de texturas consultados diretamente, entre eles ambientCG e a API do Poly Haven, não forneceram arquivos através da rede disponível. Nenhum conteúdo de licença incerta entrou no jogo. A consulta a um catálogo não representa integração dos itens listados nele.

## Do original à execução

- A carroceria anterior tinha normais constantes por face. Os painéis procedurais agora usam derivadas longitudinais e transversais de seções compartilhadas. O esportivo usa normais da malha, grupos de materiais e transformação inversa transposta na importação. A conversão separa roda, eixo de esterço e porta. A cabine dirigida usa geometria interna própria.
- O Blender recalcula normais, triangula, reduz polígonos e mapeia a malha para metros, eixo Y vertical e frente em −Z. O programa valida índices, tamanho e atributos do pacote. O rig reduz o esqueleto original a 15 transformações e duas influências por vértice. A pose usa cinemática inversa analítica nos membros e mistura de matrizes no processador.
- São 26.756, 10.702 e 2.594 triângulos no corpo vestido conforme a distância. O GT próximo tem 69.579 triângulos no desktop e 27.861 na Web. O distante tem 8.806. O HDRI passa de 1024 × 512 a 512 × 256 na Web. `tools/assets.py` monta os pacotes VC05, com 13 bytes por vértice em disco e índices de 32 bits. O arquivo do Windows vira um recurso PE. A Web o baixa junto com o Wasm.
- Os materiais usam coordenadas locais ou projeções espaciais, variação de altura, normais perturbadas, reflexão, GGX, Fresnel, cor, emissividade e rugosidade por material. Não há conjunto completo de mapas PBR por objeto, novas ilhas UV manuais, tangentes MikkTSpace, KTX2 ou Draco. A transparência do mar é aproximada por atenuação sobre fundo analítico. As ondas usam uma grade indexada e três componentes também avaliadas para flutuação.
- O resultado continua estilizado. Reutilização da mesma malha humana, acessórios procedurais, edifícios repetidos, interseções entre mãos e objetos e transições de LOD ficam visíveis. A aparência está abaixo do fotorrealismo das referências.

### Regenerar os derivados opcionais

A compilação comum usa as malhas já versionadas. Para refazer a conversão, use Blender 4.3.2 com suporte glTF e NumPy na raiz do projeto. O hash abaixo é do GLB completo utilizado.

```sh
mkdir -p build
curl -fLsS https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CarConcept/glTF-Binary/CarConcept.glb -o build/CarConcept.glb
echo 'c272098089d78c5cd9fd9f24ff50ee8acf8d932c55f2d55fc10adb6c8998966b  build/CarConcept.glb' | sha256sum -c -
blender -b -t 3 -P tools/bake.py
sha256sum -c assets/SHA256SUMS
```

As saídas do simplificador podem variar entre versões. Compare os hashes e as capturas se substituir os arquivos.
