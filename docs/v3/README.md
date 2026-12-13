# VERO CITY · relatório da Orla do Sol

**Etapa parcial, sem aprovação visual ou release da V3.** O repositório contém um projeto do Unreal Engine com código C++, arte, configuração e automação. A engine não chegou a ser executada. Não há UAssets, mapa salvo, build Win64, instalador, medições de FPS ou screenshots da V3. O [site público](https://itallovero.github.io/vero-astra/) e os [downloads para Windows](https://github.com/itallovero/vero-astra/releases/tag/v1.0.0) continuam oferecendo a V2.

[Auditoria e recuperação](AUDITORIA.md) · [Projeto e reprodução](../../unreal/README.md) · [Origem e licenças](ATIVOS.md) · [Matriz visual](VISUAL.md) · [Pedido integral](../experimento/FASE3.txt)

## O que foi possível demonstrar

| Verificação | Resultado |
|---|---|
| Preservação | Branches arquivo/v1-original e arquivo/v2-orla, tag v1.0.0 e inventário de 133 hashes. A árvore de fontes da Web e os assets da V2 permanecem intactos. |
| Web pública | [Implantação](https://github.com/itallovero/vero-astra/actions/runs/49168275332) da página d920093. Só index.html mudou no Pages. [Chrome e downloads](https://github.com/itallovero/vero-astra/actions/runs/49168278208) passaram em 13/12/2026, inclusive os dois botões, condução, câmeras, salvamento, galeria e SHA-256. O ZIP anterior permanece como publicado. |
| Arte 3D | O [teste de reimportação](reimport.txt) no Blender 4.3.2 verificou 21 FBX e 446.537 triângulos somando uma cópia de cada arquivo. Conferiu escala das peças estáticas, UVs, normais personalizadas, materiais, ossos e pesos. A cena completa repete peças. O total não equivale aos triângulos processados em um quadro. |
| Recursos | 35 definições de materiais, oito PNG 512², áudio mono e 92 posicionamentos de cenário. [Inventário e hashes](ARTE.sha256). Os materiais da Unreal ainda exigem criação e compilação pelo Editor. |
| Regras | [Linux C++20](regras.txt) com ASan e UBSan e [Windows Server 2022 com MSVC x64](https://github.com/itallovero/vero-astra/actions/runs/49176392218). Carga estática, contato, frenagem, tração, pista molhada, classificação do impacto, hora solar, dinheiro e entrega. Sintaxe do PowerShell e estruturas de dados conferidas separadamente. |
| Velocidade | Integração longitudinal por 60 s em reta ideal, 30, 60 e 120 passos/s. O Uno chegou a 350,01 km/h a 120 passos/s. Passou de 300 km/h após 352,6 m. O trecho tem 170 m. Esta conta exclui o mundo físico, colisões e transferência dinâmica de peso. Não confirma velocidade dentro do jogo. |

## Projeto nativo

Alvo selecionado **UE 5.5.4**. Versão efetivamente executada **nenhuma**. O host Debian 13 tem cota de quatro CPUs, 16 GiB de memória e cerca de 22 GiB livres. Sem GPU exposta, instalação licenciada do Editor, UBT, UAT, Visual Studio ou Windows SDK local. O runner público da etapa de testes possui MSVC, mas não tem a engine licenciada. A retomada do ambiente manteve essas condições. A integração do projeto com as APIs da Epic pode exigir correções na primeira compilação, inclusive nas propriedades de importação, eixos, nomes de slots e geração do oceano.

| Sistema | Código e conteúdo preparados, sem execução na UE | Lacunas |
|---|---|---|
| Mundo | 17 módulos da avenida, calçadas, faixa de pedestres, praia em declive, coqueiros, bancos, postes, edifícios, concessionária e oficina com mobiliário e carros de exposição. O importador monta o nível a partir da lista de posições. | Colisões e percurso sem avaliação no Editor. Sem World Partition, HLOD, PCG, Landscape ou expansão dos distritos. |
| Personagem | MakeHuman com 163 ossos, 70.692 triângulos, mochila, camiseta e cargo pretas, calçados claros e cinco intervalos de animação. ACharacter, deslocamento, salto, agachamento e câmeras. Pedestres com variação de escala e cores e dois atendentes. | Base corporal repetida, movimentos autorais iniciais. Faltam expressão facial, IK, transições naturais, animações completas de entrada, salto, nado, interação, reações e ragdoll. |
| Veículos | Uno e três variantes do GT, rodas, direção, portas dianteiras e volante separados. Luzes, som sintetizado e cockpit. Chassi Chaos com quatro sondas, aderência, freio, dano por cinco zonas e marcas locais persistidas. | Sem deformação dinâmica da malha, quebra de vidro, dano de peças detalhado ou simulação de transmissão. O painel do Uno tem mostradores fixos. Falta validar o alcance das sondas, rodas, esterçamento, capotamento e encaixe do motorista. |
| Simulação e interface | Tráfego em duas faixas, entrega cronometrada entre duas lojas, saldo, compra de GT, pintura do Uno, kit, reparo, alerta por uso não autorizado, HUD e menu radial de três ações. SaveGame próprio com estado dos carros, dinheiro e horário. | Tráfego segue trajetórias simples. Sem perseguição policial, combate, portabilidade do inventário completo, mapa, outras missões, serviços e frotas. O salvamento não transfere VC4 nem mantém a missão em andamento. |
| Renderização | Configuração DX12 SM6, Lumen por software, Virtual Shadow Maps e TSR. O importador solicita Nanite em banco, poste e coqueiro. Gera materiais PBR, iluminação, Sky Atmosphere, nuvens volumétricas, névoa, sol e segunda luz direcional. O código altera umidade, luz e aderência. | Sem comprovação de shaders, sombras, performance, chuva visível, vento, tempestade, estrelas ou aparência da lua. Ray tracing de hardware desligado. |
| Água e plugins | Water, PythonScriptPlugin e EditorScriptingUtilities declarados. Os últimos dois ficam no Editor. WaterZone e WaterBodyOcean estão previstos no script. A física usa corpos Chaos e suspensão própria. | Nenhum plugin validado no host. Sem comprovação de ondas, espuma, refração ou costa. Faltam flutuação, esteiras, embarcações e partículas. Chaos Vehicles não foi integrado. |
| Opções e GPU | Sete perfis de Low a Cinematic e Custom com qualidade de texturas, distância, sombras, reflexos, GI, vegetação, efeitos, AA, pedestres, tráfego, motion blur, campo de visão, limite de quadros, VSync e escala de resolução. | Resolução de saída por linha de comando. Sem seleção independente de qualidade de água, Lumen ou tecnologia de reconstrução. DLSS, DLAA, Reflex, FSR, XeSS, Ray Reconstruction e geração de quadros não estão integrados nem são anunciados no menu. Sem detecção automática validada. |

## Desempenho e distribuição

A meta continua sendo 60 FPS em 1920 × 1080, qualidade alta, Ryzen 5 5600, RTX 4060 8 GB e 16 GB de RAM. Não foram aferidos requisitos mínimos, VRAM, frametimes, 1% low ou desempenho nessa GPU. O [percurso de oito cenas](../../unreal/README.md) e o leitor de intervalos estão escritos. O perfil de referência exige nova execução real e análise em Unreal Insights. Toda evidência de Windows ou Web anterior à V3 continua documentada na [fase 2](../ACEITE.md).

O tamanho da Desktop Edition UE permanece desconhecido. A pasta de insumos de arte tem aproximadamente 21,3 MB. Os downloads vigentes são da **V2 OpenGL**, com [instalador de 7,82 MB](https://github.com/itallovero/vero-astra/releases/download/v1.0.0/VERO-CITY-Windows-x64-Setup.exe), [portátil de 3,21 MB](https://github.com/itallovero/vero-astra/releases/download/v1.0.0/VERO-CITY-Windows-x64-Portable.zip) e [hashes](../testes/SHA256SUMS-v1.0.0.txt). Nenhum pacote de fonte foi apresentado como jogo.

A aprovação continua pendente até abrir a Orla em uma instalação licenciada, concluir UBT e UAT, conferir os oito enquadramentos e o jogo em movimento, corrigir os defeitos e repetir a avaliação. Nenhum outro distrito foi expandido. Custo adicional de R$ 0.

## Registro da etapa

Em 13/12/2026, horário de Brasília, a etapa começou por volta das 18h42 e a conferência final ocorreu às 20h06. Transcorreram cerca de 1 h 24 min, incluindo o intervalo entre a primeira sessão e a retomada do ambiente. O [commit do projeto testado](https://github.com/itallovero/vero-astra/commit/9f66ea4c5689d852b8a06ccb547cda94d40b2d0f) precede apenas o fechamento da documentação e a inclusão das imagens de inspeção. A distribuição jogável se mantém em v1.0.0.
