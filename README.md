# VERO CITY · ASTRA

## Orla do Sol · 3.1.0-dev

**A edição Unreal Engine 5.9 já rodou no Windows x64.** Em 14 de dezembro de 2026, a equipe compilou a versão Shipping, instalou o jogo e testou oito cenas em Full HD. O teste automático confirmou o movimento do carro.

[Resultados, mudanças e integridade do backup](docs/ue59/3.1.0-dev.md) · [Projeto Unreal disponível no GitHub](unreal/README.md) · [Estudos visuais no Blender](docs/ue59/README.md) · [Créditos](docs/v3/ATIVOS.md)

O código atualizado, as oito capturas e o instalador 3.1.0-dev permanecem no backup local. A pasta `unreal/` deste repositório contém a revisão anterior. **Os downloads abaixo são da edição Maré Alta 1.2.0.**

## V2 · Maré Alta

**Contrato novo** · M → Última barca. Use E a pé no balcão de Água de Coco, depois no quiosque ao norte e no píer. Você tem 85 s para receber $1.200. O mapa aponta a próxima parada.

A versão [Orla Tropical 1.1.0](https://github.com/itallovero/vero-astra/releases/tag/v1.1.0) continua disponível.

Uma cidade costeira brasileira para explorar a pé, a nado, de moto ou de carro. Você começa na Orla do Sol, ao lado do Uno branco com a escada vermelha. Entre com **F**, siga a avenida, experimente o cockpit com **C** e abra **M** para escolher uma das quatro rotas remuneradas. O Sprint da Ponte começa no arco próximo à Astra Motors. Passe por ele ao volante para iniciar a contagem de 38 segundos.

![Orla do Sol renderizada pelo jogo](site/hero.webp)

[Jogar agora](https://itallovero.github.io/vero-astra/play/) · [Instalador Windows](https://github.com/itallovero/vero-astra/releases/download/v1.2.0/VERO-CITY-Windows-x64-Setup.exe) · [Portátil](https://github.com/itallovero/vero-astra/releases/download/v1.2.0/VERO-CITY-Windows-x64-Portable.zip) · [Web ZIP](https://github.com/itallovero/vero-astra/releases/download/v1.2.0/VERO-CITY-Web.zip) · [Versão 1.2.0 e hashes](https://github.com/itallovero/vero-astra/releases/tag/v1.2.0) · [Demonstração de 15 s](site/demo.mp4) · [Antes e depois](docs/mare/README.md) · [Teste de aceite](docs/ACEITE.md) · [Licenças](licenses/ART.txt)

Projeto experimental do VERO LABS. A primeira etapa seguiu a instrução inicial. A reconstrução gráfica foi solicitada em uma segunda intervenção e está identificada no histórico. O cenário é estilizado. O clipe percorre o jogo com entradas programadas e renderização quadro a quadro, sem áudio. Não serve de medição de desempenho.

## Como jogar

- **Web** · Abra a [página oficial](https://itallovero.github.io/vero-astra/) e escolha **JOGAR NO NAVEGADOR**. A página e o jogo em `play/` têm caminhos relativos. O ZIP Web inclui o site completo para hospedagem estática e o arquivo autônomo `VERO-CITY-Jogar.html` para uso offline.
- **Windows 10 e 11 x64** · Execute o instalador por usuário ou extraia o ZIP portátil e abra `VERO-CITY.exe`. Os dois contêm o mesmo jogo nativo. O instalador cria o atalho no menu Iniciar. Não há assinatura digital. Confira a soma com `Get-FileHash .\VERO-CITY-Windows-x64-Setup.exe -Algorithm SHA256` e o arquivo da mesma release.
- **Progresso** · Salvo no navegador por origem, em `vero-city.v4`, ou em `%LOCALAPPDATA%\VeroCity-v4.sav`. Salvar acontece durante o jogo, ao pausar e nas compras. Reiniciar pelo menu exige confirmação. Contratos em andamento, pessoas, trânsito, animações e alertas são temporários. Para desinstalar, remova a pasta `%LOCALAPPDATA%\Programs\VERO CITY` e o atalho. Isso preserva a partida.
- **Hardware estimado** · Navegador moderno com WebGL 2 e WebAssembly ou Windows x64 com driver OpenGL 3.3. Use teclado e mouse, aceleração gráfica e pelo menos 4 GB de RAM. Recomenda-se 8 GB e GPU dedicada para Web. Para o desktop a referência é Ryzen 5 5600, RTX 4060 de 8 GB e 16 GB de RAM. Não houve validação de requisitos mínimos ou de 60 FPS nessa máquina.

| Teclas | Ação |
|---|---|
| WASD, mouse ou setas | Mover ou dirigir, olhar ao redor |
| Shift, Alt esquerdo, espaço | Correr, andar devagar, saltar ou usar freio de mão |
| F, C, R | Entrar ou sair, alternar câmera, recuperar ou chamar o veículo próprio |
| E, M | Interagir na loja, em quiosques ou com pedestres, abrir mapa e contratos |
| Q, 1 a 4, G ou clique | Selecionar e ativar equipamento virtual |
| I, X, J | Inspecionar, guardar, mostrar ou recolher celular |
| Z ou Ctrl esquerdo, V | Agachar, sentar ou levantar perto de um banco. Nade entrando no mar |
| T, Y | Avançar seis horas, alternar chuva manualmente |
| H, P ou Esc | Ajuda e pausa. Use setas, Enter e P nos menus |
| F2, F3, B | Ocultar HUD, mostrar FPS e iniciar benchmark |

No navegador clique na cena para capturar o ponteiro. Na avenida, procure as fachadas iluminadas voltadas para o mar. A oficina repara ou pinta o último veículo, a concessionária vende esportivos, Pulso vende cargas e proteção, Maré troca a roupa, VERO + abastece e vende consumíveis, e a garagem guarda e retira veículos próprios. O saldo é fictício. A moto fica em frente à loja Pulso. O comércio funciona também pelo teclado.

## Arquitetura

O mesmo motor C++17 alimenta a Web e o executável de compatibilidade. A Desktop Edition V3 usa o projeto separado em Unreal Engine 5.9. A [simulação](src/game.hpp) separa estado, persistência e colisores das [malhas](src/vehicles.hpp). A [renderização](src/render.hpp) usa OpenGL 3.3 ou WebGL 2 com [GLSL](src/shaders.hpp), [quadras](src/world.hpp), [personagens](src/people.hpp), [tráfego costeiro](src/coast.hpp), [interface](src/ui.hpp) e [benchmark](src/play.hpp). GLFW cria a janela nativa. GLM fornece a matemática. Emscripten produz WebAssembly e JS. O Windows usa WinMM para áudio e DXGI para consultar memória de vídeo. As licenças de terceiros estão em [licenses](licenses/).

| Diferença | Web Edition | Windows de compatibilidade |
|---|---|---|
| Execução | WebAssembly, WebGL 2 e Web Audio | PE x64, OpenGL, WinMM |
| Perfis | Muito baixo, Baixo, Médio, Alto, Ultra | Low, Medium, High, Ultra, Extreme, Cinematic |
| Controles adicionais | Automático e Personalizado | Automático, Personalizado, janela, tela cheia, sem bordas, resolução, V-Sync e limite de FPS |
| Esportivo próximo e panorama | 27.861 triângulos, 512 × 256 | 69.579 triângulos, 1024 × 512 |
| Máximo dos perfis fixos | 510 m, 44 pedestres, 20 veículos de tráfego | 815 m, 78 pedestres, 39 veículos de tráfego |
| Sombras, oclusão de ambiente | Até 2048 px nos perfis, sem SSAO | Até 4096 px, SSAO a partir de High |

## Compilar a partir do código

Use Ubuntu 24.04, Python 3 com o comando `python`, Pillow e Emscripten 3.1.69 ativo no shell. A [automação](.github/workflows/city.yml) registra o procedimento em uma máquina limpa. Não é preciso Blender para compilar. Para refazer as malhas, consulte [Arte](docs/ARTE.md).

```sh
git clone https://github.com/itallovero/vero-astra.git
cd vero-astra
sudo apt-get update
sudo apt-get install -y build-essential python-is-python3 python3-venv libglfw3-dev libglm-dev g++-mingw-w64-x86-64-posix zip unzip curl
python -m venv .venv
. .venv/bin/activate
python -m pip install Pillow playwright
bash tools/deps.sh
sha256sum -c assets/SHA256SUMS
make -j2 web windows linux
build/city --test
bash tools/package.sh
(cd build && sha256sum -c SHA256SUMS.txt)
```

`tools/deps.sh` baixa GLFW 3.4 para MinGW e verifica o SHA-256. O empacotamento grava o instalador e o portátil, o ZIP Web, as somas e uma cópia autocontida `build/VERO-CITY-Jogar.html` para uso local. O pacote de desenvolvimento omite downloads ainda não publicados. A automação habilita os links no pacote de lançamento. Os hashes dependem do compilador e dos horários do empacotamento.

Para reproduzir o subdiretório do site, execute na raiz do projeto em Linux.

```sh
ln -sfn web build/vero-astra
python -m http.server 4173 --bind 127.0.0.1 --directory build
```

[Abrir no servidor local](http://127.0.0.1:4173/vero-astra/). Em outro terminal, com o mesmo ambiente Python e Chromium instalado, execute os testes com o navegador definido em `CHROME`.

```sh
cd build
export CHROME=/usr/bin/chromium
python ../tests/distribution.py
python ../tests/web.py
python ../tests/actions.py
python ../tests/trade.py
python ../tests/offline.py
python ../tests/benchmark_web.py
./city --shot orla
./city --bench 0
./city --bench 2
```

O benchmark também abre com **B**. `VERO-CITY.exe --test` verifica a simulação sem janela. `--bench 0` e `--bench 2` executam Low e High em cada percurso no desktop. A versão Linux é um alvo de validação. `--replay` escreve 360 quadros RGBA em 1024 × 576 no diretório atual para codificação a 24 quadros por segundo com inversão vertical.

## Publicação

A versão anterior [v1.0.0](https://github.com/itallovero/vero-astra/releases/tag/v1.0.0) corresponde ao código `0596f2c`. Os commits posteriores registram os testes externos e corrigem a automação da branch de publicação. O Pages está configurado para `gh-pages`. O script `bash tools/pages.sh` confere a árvore de um ZIP já validado. A automação usa a opção `--publish` apenas no passo de distribuição. O fluxo de verificação pública é independente do build. [Resultado do teste da versão 1.0.0](https://github.com/itallovero/vero-astra/actions/runs/49156151396).

## Experimento

[Instrução inicial](docs/experimento/INSTRUCAO.txt) · [Briefing](docs/experimento/PROMPT_MESTRE.md) · [Dez referências](docs/experimento/REFERENCIAS.md) · [Intervenção gráfica](docs/experimento/FASE2.txt) · [Notas da versão](docs/RELEASE.md)
