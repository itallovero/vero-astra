# Inventário de partida · 13/12/2026

Levantamento anterior às alterações do jogo. Árvore limpa, 133 arquivos versionados. `git fsck --no-dangling` sem erros e 41 verificações de simulação no executável Linux. O [inventário SHA-256](v2.sha256) cobre toda a árvore V2, incluindo fontes, documentação, recursos, testes e automação. Para verificar, em uma cópia da V2 execute `sha256sum -c caminho/para/v2.sha256`.

| Etapa | Ponto de recuperação | Alcance |
|---|---|---|
| V1 | [arquivo/v1-original](https://github.com/itallovero/vero-astra/tree/c4e8b09fb719c2a2ce8ea9b3f4005c2a8f062f9a) | Primeiro motor e conteúdo original |
| V2 | [arquivo/v2-orla](https://github.com/itallovero/vero-astra/tree/2083442469d109f65f5738a80e2f0311d712f610) | Reconstrução inicial e validação pública. Árvore fde37353c0ceb29b1a44a75f60942598b109056d |
| Distribuição V2 | [v1.0.0](https://github.com/itallovero/vero-astra/releases/tag/v1.0.0) | Fonte 0596f2c, Pages f57e2df, quatro anexos da release |
| V3 | v3-unreal | Desktop independente. Escopo de aprovação inicial restrito à Orla do Sol |

## Sistemas e migração

O [aceite da V2](../ACEITE.md) detalha a cobertura, testes e falhas de cada sistema. As [comparações](../ARTE.md) e [referências](../experimento/) permanecem como linha de base.

| Arquivos da V2 | Sistema existente | Decisão para a V3 |
|---|---|---|
| src/main.cpp, base.hpp, game.hpp | GLFW, Emscripten, laço, áudio sintético, entrada, opções, estado, câmera e persistência VC4 | Manter para Web. Usar GameMode, Character, câmeras, áudio e SaveGame próprios na UE. Saves isolados |
| src/render.hpp, shaders.hpp | OpenGL e WebGL2, sombras, reflexos, céu, mar, pós-processamento, benchmark | Substituir na V3 pelo renderizador nativo, água e atmosfera UE. Medir em separado |
| src/world.hpp, assets.hpp e ferramentas de bake | Malhas, setores, colisão, ruas, vegetação, seis lojas, entorno, atlas, formatos compactados | Reaproveitar escala, marcos, fontes licenciadas e paleta. Reconstruir cenário e materiais editáveis |
| src/people.hpp, play.hpp | Anatomia, poses, pedestres, câmera, equipar e usar, partículas | Reaproveitar base e pesos. Reconstruir rig, animação e interações |
| src/vehicles.hpp e simulação | Frota, suspensão, danos, personalização, condução e tráfego | Reusar identidade, posições e metas. Substituir malhas compactadas, cinemática e contatos por corpos Chaos |
| src/game.hpp e ui.hpp | Contratos, economia, resposta policial, equipamento, mapa, lojas, HUD, qualidade e pausa | Migrar regras por sistema. Deixar expansão de distritos, frota e serviços para depois da aprovação |
| site, tests, tools, Makefile, workflows | Galeria, vídeo, instalador, portátil, Wasm, testes e publicação | Preservar downloads e testes. Separar scripts UE e saída de empacotamento |

## Condições do host

Debian 13 x86-64, cota de 4 CPUs, 16 GiB de memória e cerca de 22 GiB de disco livre. Sem dispositivo gráfico NVIDIA ou /dev/dri, driver Vulkan de hardware, UnrealEditor, UnrealBuildTool, RunUAT, Visual Studio ou Windows SDK. Blender 4.3.2 disponível. A consulta autenticada ao repositório restrito da Epic retornou 404 e a de runners privados retornou 403. Não foi possível confirmar outro host habilitado. Mesmo com o código da Epic, este Linux não oferece a cadeia nativa de build Win64. A licença e a instalação da engine ficam com o titular. Nenhum ajuste de segurança, compra ou serviço pago.
