# VERO CITY · Relatório de aceite da versão 1.0.0

Para a edição 1.1.0, consulte [Orla Tropical](tropical/README.md).

**Escopo** · VERO LABS, experimento ASTRA, 13 de dezembro de 2026. A etapa inicial corresponde ao [pedido original](experimento/INSTRUCAO.txt) e ao [briefing](experimento/PROMPT_MESTRE.md) até `c4e8b09`. A segunda instrução criativa, [Graphics Overhaul](experimento/FASE2.txt), iniciou uma etapa distinta. Os resultados a seguir incluem essa intervenção. O registro da base está em `0ae7888`, a primeira reconstrução em `a4b1f6f`, a expansão em `6a41cdd` e a otimização e as imagens em `1655513`. O orçamento adicional foi zero.

## Situação da publicação

**Publicado e verificado.** [Página inicial](https://itallovero.github.io/vero-astra/) · [Jogo direto](https://itallovero.github.io/vero-astra/play/) · [Teste público no GitHub Actions](https://github.com/itallovero/vero-astra/actions/runs/49156151396) · [Trechos do log](testes/publicacao.txt).

O Chromium remoto abriu a URL pública, carregou os arquivos com HTTP 200, entrou no Uno, alternou a câmera, dirigiu e conferiu a gravação local. A página pública passou em galeria, comparação e reprodução do vídeo, em 1440 × 900 e 390 × 844. Essas larguras testam a página de distribuição. A jogabilidade exige teclado e mouse. A soma dos arquivos de play/ é 2.882.743 bytes antes da compressão HTTP, sem a imagem de carregamento e a galeria. O WebAssembly e o arquivo orla.bin servidos pelo Pages têm exatamente os mesmos SHA-256 dos arquivos dentro do ZIP da release.

A API geral do Pages ainda retornou `errored` na última consulta. A implantação específica de f57e2df retornou `succeed`, o registro de deployment confirmou `success` e o teste independente da URL e dos quatro downloads passou às 16h58min33s. A confirmação de funcionamento é baseada nesse acesso externo. A publicação anterior da branch foi substituída enquanto aguardava na fila.

[Release pública v1.0.0](https://github.com/itallovero/vero-astra/releases/tag/v1.0.0) criada em 13/12/2026 às 16h50 de Brasília a partir do [commit 0596f2c](https://github.com/itallovero/vero-astra/commit/0596f2c94993a0f557aadecfb491885cdfe61d31). Os três pacotes e o manifesto retornaram HTTP 200 em downloads sem autenticação. Os três hashes coincidiram com [SHA256SUMS.txt](testes/SHA256SUMS-v1.0.0.txt) e os dois ZIPs passaram na verificação de integridade. O binário instalado a partir da release coincidiu com o portátil e passou nas 40 verificações pelo Wine. [Cockpit da release instalada](testes/release-cockpit.webp) · [Moto no ZIP Web](testes/release-moto.jpg) · [Ações no Chromium](testes/acoes.jpg).

| Arquivo publicado | Bytes |
|---|---:|
| [Instalador](https://github.com/itallovero/vero-astra/releases/download/v1.0.0/VERO-CITY-Windows-x64-Setup.exe) | 7.819.776 |
| [Portátil](https://github.com/itallovero/vero-astra/releases/download/v1.0.0/VERO-CITY-Windows-x64-Portable.zip) | 3.212.409 |
| [Web com site e vídeo](https://github.com/itallovero/vero-astra/releases/download/v1.0.0/VERO-CITY-Web.zip) | 17.328.469 |
| [Manifesto](https://github.com/itallovero/vero-astra/releases/download/v1.0.0/SHA256SUMS.txt) | 283 |

A [execução de lançamento](https://github.com/itallovero/vero-astra/actions/runs/49155578335) passou em build, test-windows e distribute. O estágio de implantação pela main falhou porque a regra do ambiente permite publicar a partir de gh-pages. A regra permaneceu intacta. A branch [gh-pages em f57e2df](https://github.com/itallovero/vero-astra/tree/f57e2dfb07a443a5105b91f33ce78d759bd9a723) contém a árvore exata do ZIP publicado, conferida em modo de leitura pelo script de implantação. A automação da main foi ajustada para trabalhar com essa fonte. [Acompanhar implantação](https://github.com/itallovero/vero-astra/actions/runs/49155882656).

A configuração direta do Pages pela integração do ambiente devolveu HTTP 403. O GitHub ativou o fluxo nativo de Pages ao receber a branch estática `gh-pages`. A revisão automática recusou inicialmente a liberação dos domínios de envio e de consulta pelo risco de transferência externa. O autor autorizou expressamente os dois destinos e os quatro arquivos. A nova solicitação de rede expirou. A automação pública do próprio repositório compila e testa os pacotes e faz a publicação com as permissões do GitHub. Os arquivos locais e os gerados pelo Actions são compilações independentes. Para verificar um download use sempre o SHA-256 da mesma distribuição.

## Evidência

- [Comparação de sete cenas e procedência](ARTE.md) · [Quadro de quatro pares](comparacao.jpg) · [Demonstração](../site/demo.mp4)
- [Simulação em Linux](testes/linux.txt) · [Executável Windows](testes/windows.txt) · [Cabine renderizada pelo executável instalado no Wine](testes/windows-cockpit.webp)
- Chromium em HTTP local em `/vero-astra/` com [jogo a pé](testes/walking.jpg), [embarque](testes/driving.jpg), [cabine](testes/cockpit-web.jpg), [movimento](testes/moving.jpg) e [pausa](testes/paused.jpg). [Comparador da página](testes/compare1440.jpg).
- A [validação da branch](https://github.com/itallovero/vero-astra/actions/runs/49154646600) conferiu a compilação, a navegação em Chrome e a instalação em Windows Server 2022. O teste Windows sem janela compara o binário instalado com o portátil, verifica o atalho e executa a simulação. Não testa o driver gráfico do Windows 10 ou 11.
- O clipe é uma gravação roteirizada a 24 quadros por segundo com intervalos fixos, 360 quadros renderizados pelo motor. Os indicadores de desempenho abaixo vêm do relógio do benchmark ao vivo.

## Critérios de jogo

| Critério | Estado | Resultado e fronteiras |
|---|---|---|
| Leitura dos dois pacotes e dez imagens | Implementado | Registro nominal e hashes. Os conceitos serviram de orientação. O motor não os carrega |
| Exploração contínua e bairros | Implementado | 64 quadras de 80 m no traçado, eixo longitudinal de cerca de 1,3 km, centro, orla, praia, Jardins, área industrial e vias conectadas. Limites físicos no perímetro |
| Arquitetura e pontos de interesse | Parcial | Prédios com varandas, fachadas e letreiros, telhados residenciais, área portuária com guindastes, terminal e pista, marina, roda-gigante, terraço, trecho coberto e estrutura estaiada. Não há apartamentos e mansões exploráveis, grande rede rodoviária, aeroporto operacional nem restaurante com serviço |
| Protagonista e população | Parcial | Base anatômica MakeHuman, 15 articulações de controle, dedos na malha, IK de dois elos, roupas ajustadas com dobras, mochila, cabelo, olhos e piscadas. Variações de proporção, pele, roupa e acessórios compartilham uma base. Faltam expressões completas, barba fio a fio, rig dos dedos e variedade de rostos |
| Movimento e poses | Parcial | Andar, corrida, sprint, salto, agachar, nadar, subir degraus, sentar no banco, gesticular, celular, embarque, desembarque, uso de equipamento e breve queda por impacto. Entrada interpolada e pose de condução simplificadas. A queda integra um ângulo e uma velocidade. Sem ragdoll articulado, captura de movimentos, diálogo falado ou retargeting de biblioteca |
| Câmeras e comandos | Implementado | Primeira e terceira pessoa a pé e ao dirigir, cockpit, mouse capturado, setas, sensibilidade, FOV, pausa e instruções. Pode ocorrer recorte da câmera, especialmente em espaços pequenos |
| Uno branco com escada | Implementado | Veículo inicial próprio. Malha seccional, pneus, retrovisores, bancos, grade, faróis, lanternas, bagageiro e escada. 350,894 km/h medidos na simulação em pista livre, sem turbo |
| Frota terrestre | Parcial | 24 unidades persistentes. Três variações de esportivo dividem um modelo, além de sedã, táxi, patrulha, SUV, picape, ambulância, ônibus, caminhão e moto. Eixos móveis, suspensão visual, direção, instrumentos e animação de uma porta onde aplicável. Nem todas as cabines, portas e componentes têm modelos exclusivos. A patrulha integra o tráfego |
| Aeronaves e embarcações | Parcial | Três tamanhos de avião, helicóptero e variante de patrulha, lancha, iate, pesca e moto aquática. Trajetórias programadas, hélices, rotores, luzes, leme e balanço. Uso cenográfico. Sem pilotagem, entrada, física de voo, colisores individuais ou flutuação por forças |
| Dinâmica veicular | Implementado | Simulação arcade com massa, aceleração, frenagem, marcha a ré, combustível, aderência lateral, efeito da chuva, freio de mão, inclinação, esterço, rotação de rodas, capotamento e recuperação |
| Danos por contato | Parcial | Três amostras circulares contra paredes, contatos entre veículos, intensidade por componente da velocidade, até 64 regiões de dano por unidade, deformação local, riscos, trincas, faíscas e efeitos em motor, alinhamento e eixo. Persistem após sair e recarregar. A moto recebe efeitos mecânicos sem a deformação de painéis. Sem malha física de corpo mole, peças destacáveis ou destruição generalizada |
| NPCs, patrulhas e pulso | Parcial | Pedestres caminham, reagem e propõem contratos. Tráfego usa faixas e ciclo de sinais. Alerta causa perseguição e pode expirar. IA local simples, pode haver sobreposição, bloqueios e reposição perceptível de agentes |
| Equipamento virtual | Parcial | Menu radial, pulso de energia, escudo, kit e turbo com custos, estados e efeitos. Modelo original de dispositivo, poses de equipar, inspecionar, usar e guardar em primeira e terceira pessoa. Cargas compradas. Faltam recarga manual animada, poses de precisão e variedade avançada de modelos |
| Comércio e economia | Implementado | Seis interiores abertos, transações verificadas, conservação do saldo, recompensas e três contratos com tempo e pontos de passagem. Sem pagamento real |
| HUD, mapa e persistência | Implementado | Mapa derivado das ruas, posição, destino, lojas, patrulhas, vida, escudo, velocidade e dinheiro. Save VC4 local, compatível com a fase anterior. Reinício com confirmação. Sem nuvem |
| Áudio | Parcial | Osciladores e síntese de sons de motor e efeitos, com controle de silêncio. Sem gravações ambientais, vozes ou trilha. Saída audível no computador do usuário não verificada |

## Critérios gráficos e de plataforma

| Critério | Estado | Resultado e fronteiras |
|---|---|---|
| Água | Parcial | Deslocamento da grade oceânica, normais variáveis, luz especular, reflexo planar, Fresnel, profundidade e refração analítica sobre areia, espuma, partículas ao entrar, esteiras e flutuação. Sem refração de toda a cena, simulação de fluidos ou câmera subaquática |
| Céu, sombras e clima | Parcial | Panorama RGBM, céu procedural, sol direcional, nascer e pôr, ciclo completo, Lua, estrelas, nuvens, névoa, sombras dinâmicas, chuva e asfalto molhado. O panorama é fixo e tingido. Não há adaptação fotométrica contínua, iluminação ou nuvens volumétricas físicas |
| Vegetação | Parcial | Palmeiras instanciadas, folhas, arbustos, canteiros, flores, vento e sombras. Poucas espécies e variedade limitada de gramados e árvores |
| Materiais | Parcial | Normais suaves, altura procedural, GGX, Fresnel, reflexos, pinturas, metal, vidro, calçada, piso, asfalto, tecido e areia. Sem biblioteca completa de mapas 2K/4K ou fluxo PBR fotométrico integral |
| Desktop nativo | Implementado | C++17 e OpenGL 3.3 com executável PE x64 estático para MinGW. Presets até Cinematic, janela, resolução, V-Sync, limite, alcance, densidade, qualidade de sombras, reflexos, SSAO e física |
| Web estática | Implementado | WebAssembly e WebGL 2, carregamento por etapas, mesmo mundo e lógica, menor GT e HDRI. Controles de qualidade, escala automática e caminhos relativos para Pages. Sem controles de toque |
| Visibilidade, streaming e memória | Parcial | Instancing, frustum horizontal, rejeição por oclusores sólidos, carregamento e liberação de detalhe por quadra, LOD e buffers reutilizados. Arquivo de malhas baixado inteiro no início. Cache HTTP do navegador. Sem CDN dedicada, streaming de texturas por nível, service worker, BC ou KTX2 |
| Pós-processamento | Parcial | Filtro de bordas espacial, glow, correção de cor, vinheta, chuva e oclusão de contato por profundidade no desktop. Sem desfoque de movimento, profundidade de campo física, HDR de saída, tesselação de hardware ou partículas de simulação por GPU |
| Detecção de hardware | Parcial | Renderizador e API GL, monitor, resolução e informações de CPU, threads, RAM e memória dedicada DXGI quando disponíveis. O navegador pode ocultar identificadores. A recomendação é heurística. GPU híbrida pode expor adaptadores diferentes |
| Tecnologias proprietárias e ray tracing | Não implementado | A rota OpenGL 3.3 e WebGL 2 não integra DLSS, DLAA, Reflex, Ray Reconstruction, FSR, XeSS, geração de quadros simples ou múltipla, iluminação global dinâmica, ray tracing ou path tracing. Nenhuma opção na interface anuncia tais recursos. Alternativas efetivas são escala espacial, antialiasing, sombras por mapa e reflexos planares |
| Benchmark e métricas | Parcial | Oito cenários, média, mínimo, 1% low, frametime, resolução interna e perfil. Uso de CPU e pico do processo via Windows. GPU ocupada, consumo de VRAM e consumo de RAM do navegador indisponíveis. Sem geração de quadros |
| 1080p a 60 FPS e compatibilidade ampla | Não verificável | Sem RTX 4060 ou drivers de GPU física neste ambiente. Testes via software não validam esse alvo. Não se testaram Safari, Firefox, celular ou jogabilidade em Windows cliente |

## Testes e reprodução

As [instruções](../README.md) incluem compilação, benchmark e controles. A suíte `--test` tem 40 verificações. Testa regras e colisores de referência sem janela, incluindo pista livre, impactos, raspagem, redução de desempenho, reparo, transações, contrato, arquivo de progresso, movimentos e veículos. Não percorre o mapa inteiro nem certifica todos os ângulos de câmera. O teste de comércio usa posições de partida injetadas no save e percorre os menus reais pelo teclado. O teste autocontido injeta o HTML no navegador com rede desligada, porque o ambiente não permite navegar diretamente em file URLs. Não garante o comportamento de armazenamento de todos os navegadores em arquivos locais.

A comparação de tempos entre máquinas exige repetir a mesma edição, perfil e resolução. O teste nativo saiu do executável instalado no Wine 10, Mesa 25.0.7 llvmpipe. O teste Web usou Chromium 156 e SwiftShader. A máquina tem limite de 4 CPUs e 16 GiB de RAM. Os quadros são renderizados diretamente. O FPS mostrado não mede a taxa física de apresentação do monitor. Os perfis aqui não são equivalentes entre edições.


### FPS médios nos pacotes públicos

Os seguintes números são uma segunda execução completa, após baixar o instalador e o ZIP Web da release. A edição Web rodou em HTTP local, isolando a renderização do tempo de rede. A navegação pública foi testada separadamente. Os arquivos de log identificam resolução, tempos, mínimo e 1% low por cena.

| Cena | [Windows Low](testes/release-win0.txt) | [Windows High](testes/release-win2.txt) | [Web Muito baixo](testes/release-web.txt) | [Web Alto](testes/release-web.txt) |
|---|---:|---:|---:|---:|
| Interna, px | 716 × 403 | 1152 × 648 | 537 × 302 | 960 × 540 |
| Centro de dia | 21,8 | 7,0 | 4,8 | 0,8 |
| Orla à noite | 21,0 | 6,1 | 5,6 | 0,8 |
| Tráfego intenso | 19,2 | 5,2 | 4,9 | 0,8 |
| Alta velocidade | 25,1 | 7,8 | 6,1 | 1,0 |
| Impacto frontal | 22,6 | 6,8 | 3,6 | 0,6 |
| Calçadão | 16,2 | 5,1 | 4,7 | 0,9 |
| Chuva e reflexos | 21,1 | 5,8 | 5,4 | 0,9 |
| Astra Motors | 18,8 | 6,0 | 3,4 | 0,6 |
| **Média da release pública** | 20,7 | 6,2 | 4,8 | 0,8 |

Pico de memória residente e CPU medida pelo processo na release para Windows, respectivamente 341,8 MiB e 61,39% em Low e 437,1 MiB e 65,49% em High. As duas séries usam o mesmo ambiente de software. A variação entre elas é compatível com medições curtas em uma máquina compartilhada.

### FPS médios na compilação local de desenvolvimento

| Cena | Windows Low | Windows High | Web Muito baixo | Web Alto |
|---|---:|---:|---:|---:|
| Interna, px | 716 × 403 | 1152 × 648 | 537 × 302 | 960 × 540 |
| Centro de dia | 23,3 | 7,0 | 4,7 | 0,8 |
| Orla à noite | 20,1 | 6,0 | 5,4 | 0,9 |
| Tráfego intenso | 18,8 | 5,1 | 4,9 | 0,8 |
| Alta velocidade | 26,7 | 7,6 | 5,6 | 1,0 |
| Impacto frontal | 23,7 | 6,5 | 3,8 | 0,7 |
| Calçadão | 16,5 | 5,1 | 4,6 | 0,7 |
| Chuva e reflexos | 20,0 | 5,8 | 5,3 | 0,9 |
| Astra Motors | 19,6 | 5,6 | 3,3 | 0,6 |
| Compilação local otimizada, média simples das oito cenas | 21,1 | 6,1 | 4,7 | 0,8 |
| Após reconstrução, antes da otimização | 17,0 | 5,3 | 4,2 | 0,8 |
| Primeira versão, antes da reconstrução | 29,2 | 9,4 | 7,2 | 1,3 |

No Windows, o pico de memória residente foi 347,1 MiB em Low e 437,4 MiB em High. O tempo de CPU do processo dividido pelo tempo real e pelo número de threads informado pelo Windows foi de 60,88% e 64,98%, respectivamente. A janela nativa era de 1280 × 720, a área do navegador de 960 × 540. A edição Web em Alto foi impraticável em rasterização por software. Mesmo com a otimização, a reconstrução tem custo maior que a primeira versão. Para jogar, priorize aceleração gráfica e comece pelo perfil automático.

Em cada cena, o motor espera cerca de 0,33 s, coleta por aproximadamente 3 s e exige ao menos quatro quadros. O tempo total é dividido pelo número de quadros. O mínimo usa o maior intervalo e o 1% low usa o tempo médio do 1% mais lento, arredondado para cima. Nas cenas de quatro quadros essa estatística equivale ao mínimo e tem baixa precisão. No impacto, a colisão depende do avanço de simulação. Hardware muito lento pode encerrar a cena antes de o carro atingir a parede. A colisão é coberta à parte por teste determinístico. A média simples acima atribui peso igual a cada percurso. Renderização, escalonamento da máquina, cache e processos concorrentes podem variar entre as execuções.

| Medições com FPS médio, mínimo, 1% low, ms e amostra | Low | High | Web, dois perfis |
|---|---|---|---|
| Fase inicial | [Log](testes/antes-0.txt) | [Log](testes/antes-2.txt) | [Log](testes/antes-web.txt) |
| Reconstrução | [Log](testes/orla-0.txt) | [Log](testes/orla-2.txt) | [Log](testes/orla-web.txt) |
| Revisão otimizada | [Log](testes/windows-low.txt) | [Log](testes/windows-high.txt) | [Log](testes/web.txt) |

[Perfil Web Muito baixo](testes/options0.jpg) · [Relatório](testes/report0.jpg) · [Perfil Web Alto](testes/options1.jpg) · [Relatório](testes/report1.jpg)

## Registro temporal

Em 13/12/2026, horário de Brasília, o pacote inicial ficou disponível às 14h55min48s e o primeiro commit foi feito às 14h57min07s. A segunda instrução e o pacote de reconstrução chegaram às 15h29min18s. A extração da segunda etapa ocorreu às 16h20min03s, depois da espera pela configuração de rede. A release foi publicada às 16h50min51s e a implantação do site foi confirmada às 16h57min41s. O intervalo observado foi de **1h55min03s até a release** e **2h01min53s até o site** e **2h02min45s até o fim da verificação pública**, incluindo cerca de 50 minutos de espera, testes e filas do GitHub. Isso não mede trabalho contínuo nem tempo de GPU.
