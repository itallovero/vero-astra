# VERO CITY · projeto Desktop da Orla

**Fonte de desenvolvimento para UE 5.5.x. Ainda sem build verificada.** O alvo escolhido é 5.5.4 para Windows x64. A [versão de compatibilidade 1.2.0](https://github.com/itallovero/vero-astra/releases/tag/v1.2.0) usa OpenGL. Consulte o [relatório da etapa](../docs/v3/README.md), a [auditoria](../docs/v3/AUDITORIA.md) e as [licenças](../docs/v3/ATIVOS.md).

## Maré Alta

O importador agora espera 31 FBX. Os [arquivos adicionais](Art/Mare) incluem moradores com esqueletos individuais, 41 texturas, dois quiosques e um trapiche. Use uma cópia limpa na primeira importação desta revisão. O nível gerado anteriormente não inclui esses objetos. **M** inicia ou cancela a missão Última barca. **E** retira o pedido e o gelo e entrega no píer. O mapa da Unreal tem uma geometria própria e o trapiche fica entre os dois quiosques. As instruções de [regeneração e validação](../docs/mare/README.md) incluem Blender e os limites do teste fora da engine.

## Estrutura

- [VeroCity.uproject](VeroCity.uproject), [Config](Config) e [Source](Source) definem os alvos Game e Editor, Win64, DX12 e shaders SM6.
- [Orla.cpp](Source/Vero/Orla.cpp) contém o modo de jogo, movimento, câmeras, interações, persistência, população, clima e coleta de dados. [Display.cpp](Source/Vero/Display.cpp) usa HUD e GameUserSettings.
- [OrlaCar.cpp](Source/Vero/OrlaCar.cpp) aplica forças a um chassi rígido Chaos. As quatro sondas medem o solo em cada eixo. [Ride.h](Source/Vero/Ride.h) usa SI, com conversão para centímetros na aplicação das forças. O script [catalog.py](Tools/catalog.py) extrai os quatro primeiros ajustes da [frota Web](../src/vehicles.hpp). Para atualizar a tabela, execute `python unreal/Tools/catalog.py` na raiz.
- [Art](Art) contém os insumos FBX, PNG, áudio e manifesto. A origem de um veículo é o solo entre os eixos, com X para frente. Os FBX usam centímetros. As posições do cenário já estão no espaço UE. O importador verifica a extensão dos eixos e falha se a orientação ou escala alterar essas dimensões.
- [build_orla.py](Content/Python/build_orla.py) é executado no Editor. Constrói os materiais, importa as malhas, ajusta colisões e cria o nível `/Game/Orla/Orla`. O script usa a rota FBX clássica com Interchange FBX desativado para este projeto. O mapa e os UAssets precisam ser gerados localmente. O arquivo .uproject aberto sozinho inicia no mapa Entry.

## Build em uma instalação licenciada

Ferramentas previstas para o desenvolvedor incluem UE 5.5.4, Visual Studio 2022 com compilador MSVC x64, ferramentas de desenvolvimento de jogos em C++, SDK do Windows, PowerShell e uma GPU com driver DX12 SM6. A versão final distribuível deverá incluir os pré-requisitos de execução. O jogador não precisará do Editor. O projeto utiliza recursos da instalação local e se mantém separado de VC4.

Na raiz de uma cópia limpa do repositório, com o Editor fechado, o primeiro comando verifica as dependências. O segundo chama UBT, Editor e UAT. Substitua a raiz da instalação quando necessário.

```powershell
$env:UE55_ROOT = 'C:\Program Files\Epic Games\UE_5.5'
.\unreal\Tools\Build-Win64.ps1 -Probe
.\unreal\Tools\Build-Win64.ps1 -Configuration Development
```

O [script](Tools/Build-Win64.ps1) conclui a importação apenas se encontrar a marca de sucesso no log e o mapa salvo. Preserva conteúdo preexistente. Para empacotar novamente um nível já validado na mesma instalação, use `-ReuseContent`. Para uma nova importação utilize uma cópia limpa, pois alterações manuais sob Content/Orla ficam fora do Git. O diretório `build/Win64-Development-*` deve conter o log da importação, a pasta Windows, o ZIP e o SHA-256. A opção `Shipping` gera um candidato local. O script não publica na internet.

## Controles previstos no código

| Entrada | Função |
|---|---|
| WASD, mouse, Shift, Ctrl esquerdo, Espaço | Explorar, olhar, correr, agachar, saltar |
| F, C, R | Entrar ou sair a baixa velocidade, trocar a câmera, recuperar o veículo |
| WASD, Espaço, botão direito | Acelerar, frear ou dar ré, esterçar, freio de mão e visão livre ao dirigir |
| E, 1–3 | Iniciar ou avançar uma entrega entre oficina e loja, falar com pedestre próximo ou adquirir um GT na loja |
| P, T | Pintura do Uno e reparos na oficina |
| Q com 1–3, depois clique | Escolher e acionar kit, orientação ou salvamento |
| G e setas | Abrir, navegar e fechar as opções de vídeo |
| B, N, F5 | Avançar três horas, alternar umidade e neblina, salvar |

## Verificação da versão jogável

Na pasta Windows de uma build Development, execute `.\VeroCity.exe -OrlaCapture -windowed -ResX=1920 -ResY=1080 -log`. O modo usa um estado separado e desativa a gravação da partida. A rota pede oito PNG com HUD e um CSV sob `Saved/Orla/<data-UTC>`. Verifique a pasta indicada pela linha `ORLA_CAPTURE_END` no log. A rota limita a interação do operador por convenção e não injeta medições. Evite entradas manuais durante o percurso.

O comando `python unreal/Tools/report.py CAMINHO_DA_ROTA` lê os oito PNG e o CSV. O relatório verifica resolução, movimento e presença das cenas. Cada etapa reserva três segundos de aquecimento e cerca de cinco de amostragem. O cálculo usa o relógio monotônico entre ticks do jogo. A média é 1.000 dividido pelo intervalo médio em ms. O mínimo usa o maior intervalo. O 1% low usa a média dos intervalos mais lentos, arredondando a quantidade para cima. A RAM é a memória física do processo. Esses dados não medem apresentação do monitor nem isolam custo de GPU. Para conferir as causas de quadros lentos, grave uma execução Development com `-trace=cpu,gpu,frame,bookmark -statnamedevents` e analise em Unreal Insights. Confira `stat unit`, `stat gpu`, `stat RHI` e GPU Visualizer em uma segunda execução separada da medição.

## Verificações independentes da engine

A partir da raiz, com Python 3.11+, Blender 4.3.2 e um compilador C++20, execute os seguintes testes.

```sh
python unreal/Tests/check.py
sha256sum -c docs/v3/ARTE.sha256
blender -b -t 4 --python-exit-code 1 -P unreal/Tests/reimport.py
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie unreal/Tests/simulation.cpp -o build/rules
./build/rules
```

O [workflow manual](../.github/workflows/orla-check.yml) testa o catálogo, as regras isoladas com MSVC e a sintaxe do PowerShell num runner público padrão. Ele não possui cópia do Editor nem produz o jogo.
