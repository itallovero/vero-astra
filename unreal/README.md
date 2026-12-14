# VERO CITY · projeto Desktop da Orla

**Projeto C++ para UE 5.9.x no Windows x64.** Extraia o conteúdo completo e execute `INICIAR-VERO.cmd` na raiz. Veja [os pré-requisitos e atalhos](../LEIA-ME-UE59.txt) e a [inspeção da arte no Blender](../docs/ue59/README.md). As instruções desta página descrevem a revisão anterior ao [teste local da 3.1.0-dev](../docs/ue59/3.1.0-dev.md). O instalador e as alterações dessa compilação ainda estão no backup local.

A [versão de compatibilidade 1.2.0](https://github.com/itallovero/vero-astra/releases/tag/v1.2.0) usa OpenGL e continua independente. O [relatório](../docs/v3/README.md) e a [auditoria](../docs/v3/AUDITORIA.md) registram a primeira revisão do projeto. [Licenças](../docs/v3/ATIVOS.md).

## Orla do Sol

O importador usa 40 arquivos FBX. [Maré Alta](Art/Mare) fornece sete personagens, quiosques e o píer. [Sol](Art/Sol) adiciona a rua de retorno, a orla de pedra portuguesa, o hotel, a roda-gigante, a praia mobiliada e o horizonte. **M** inicia ou cancela Última barca. **E** retira o pedido e o gelo e entrega no píer. Confira o ponto laranja no minimapa durante os contratos.

## Estrutura

- [VeroCity.uproject](VeroCity.uproject), [Config](Config) e [Source](Source) definem os alvos Game e Editor, Win64, DX12 e shaders SM6.
- [Orla.cpp](Source/Vero/Orla.cpp) contém o modo de jogo, movimento, câmeras, interações, persistência, população, clima e coleta de dados. [Display.cpp](Source/Vero/Display.cpp) usa HUD e GameUserSettings.
- [OrlaCar.cpp](Source/Vero/OrlaCar.cpp) aplica forças a um chassi rígido Chaos. As quatro sondas medem o solo em cada eixo. [Ride.h](Source/Vero/Ride.h) usa SI, com conversão para centímetros na aplicação das forças. O script [catalog.py](Tools/catalog.py) extrai os quatro primeiros ajustes da [frota Web](../src/vehicles.hpp). Para atualizar a tabela, execute `python unreal/Tools/catalog.py` na raiz.
- [Art](Art) contém os insumos FBX, PNG, áudio e manifesto. A origem de um veículo é o solo entre os eixos, com X para frente. Os FBX usam centímetros. As posições do cenário já estão no espaço UE. O importador verifica a extensão dos eixos e falha se a orientação ou escala alterar essas dimensões.
- [build_orla.py](Content/Python/build_orla.py) é executado no Editor. Constrói os materiais, importa as malhas, ajusta colisões e cria o nível `/Game/Orla/Orla`. O script usa a rota FBX clássica com Interchange FBX desativado para este projeto. O mapa e os UAssets precisam ser gerados localmente. O arquivo .uproject aberto sozinho inicia no mapa Entry.

## Build em uma instalação licenciada

O [iniciador](../INICIAR-VERO.cmd) lê a versão da instalação, verifica as dependências C++ e cria um projeto separado em `build\UE59`. A cópia inclui `Source`, `Config`, `Art`, `Content\Python` e o descritor. O código limita a duas ações paralelas a compilação do módulo do Editor. A primeira abertura pode gastar tempo compilando shaders.

Quando não há um executável Python auxiliar compatível, o iniciador usa o Windows PowerShell incluído no Windows. A importação sempre roda no próprio Editor pelo plugin PythonScriptPlugin. Para selecionar um interpretador auxiliar opcional, defina `VERO_PYTHON` com o caminho completo de um Python 3.11+ x64. O [fluxo Python](Tools/win64.py) e o fluxo nativo usam caches separados. O início de cada execução registra o caminho escolhido em `build\logs\inicio-*\inicio.txt`.

O comando padrão executa `UnrealEditor.exe -game` com DX12, 1920 × 1080, perfil Alto, TSR de 75% e limite de 60 FPS. O limite é configurável. Para trabalhar no mapa gerado, use `ABRIR-EDITOR.cmd`. O projeto original continua sem mapa binário. O caminho exato de cada cópia é registrado em `build\logs\<data>\projeto.txt`.

Também é possível usar PowerShell na raiz do projeto.

```powershell
$env:UE59_ROOT = 'D:\epicgames\UE_5.9'
.\unreal\Tools\Build-Win64.ps1 -Probe
.\unreal\Tools\Build-Win64.ps1 -Mode play
.\unreal\Tools\Build-Win64.ps1 -Mode package -Configuration Development
```

O script verifica a marca da importação no log e os arquivos correspondentes. Se o conteúdo e a versão da engine permanecem iguais, reutiliza a cópia válida. A opção `-ReuseContent` exige uma importação concluída. Alterar as fontes ou os insumos originais gera outra cópia. Guarde backups de mapas editados e partidas. O diretório `build\Win64-Development-*` ou, no modo nativo, `build\logs\inicio-*\Pacote` recebe a pasta Windows, o ZIP e o SHA-256 ao fim do empacotamento. O script não faz publicação externa.

## Controles previstos no código

| Entrada | Função |
|---|---|
| WASD, mouse, Shift, Ctrl esquerdo, Espaço | Explorar, olhar, correr, agachar, saltar |
| F, C, R | Entrar ou sair a baixa velocidade, trocar a câmera, recuperar o veículo |
| WASD, Espaço, botão direito | Acelerar, frear ou dar ré, esterçar, freio de mão e visão livre ao dirigir |
| E, 1–3 | Iniciar ou avançar uma entrega entre oficina e loja, falar com pedestre próximo ou adquirir um GT na loja |
| P, T | Pintura do Uno e reparos na oficina |
| Q com 1–3, depois clique | Escolher e acionar kit, orientação ou salvamento |
| V no fim do píer, H | Alternar a vista panorâmica e a interface, respectivamente |
| M, E | Aceitar ou cancelar Última barca e interagir a pé com cada ponto |
| G e setas | Abrir, navegar e fechar as opções de vídeo |
| B, N, F5 | Avançar três horas, alternar umidade e neblina, salvar |

## Verificação da versão jogável

Na raiz, `MEDIR-DESEMPENHO.cmd` solicita a rota em modo de jogo no Editor. Com o interpretador auxiliar, o iniciador gera `relatorio.json` após o encerramento. No modo nativo, use `python unreal/Tools/report.py CAMINHO_DA_ROTA --save` para produzir o mesmo relatório a partir das imagens e dos tempos coletados. As capturas ficam em `Saved/Orla` no projeto gerado. Se o programa for fechado cedo, o iniciador recusa medições de execuções anteriores.

Na pasta Windows de uma build Development, execute `.\VeroCity.exe -OrlaCapture -windowed -ResX=1920 -ResY=1080 -log`. O modo usa um estado separado e desativa a gravação da partida. A rota pede oito PNG com HUD e um CSV sob `Saved/Orla/<data-UTC>`. Verifique a pasta indicada pela linha `ORLA_CAPTURE_END` no log. A rota limita a interação do operador por convenção e não injeta medições. Evite entradas manuais durante o percurso.

O comando `python unreal/Tools/report.py CAMINHO_DA_ROTA` lê os oito PNG e o CSV. O relatório verifica resolução, movimento e presença das cenas. Cada etapa reserva três segundos de aquecimento e cerca de cinco de amostragem. O cálculo usa o relógio monotônico entre ticks do jogo. A média é 1.000 dividido pelo intervalo médio em ms. O mínimo usa o maior intervalo. O 1% low usa a média dos intervalos mais lentos, arredondando a quantidade para cima. A RAM é a memória física do processo. Esses dados não medem apresentação do monitor nem isolam custo de GPU. Para conferir as causas de quadros lentos, grave uma execução Development com `-trace=cpu,gpu,frame,bookmark -statnamedevents` e analise em Unreal Insights. Confira `stat unit`, `stat gpu`, `stat RHI` e GPU Visualizer em uma segunda execução separada da medição.

## Verificações independentes da engine

A partir da raiz, com Python 3.11+, Blender 4.3.2 e um compilador C++20, execute os seguintes testes.

```sh
python -X utf8 unreal/Tests/check.py
python -X utf8 unreal/Tests/test_launcher.py
sha256sum -c docs/v3/ARTE.sha256
blender -b -t 4 --python-exit-code 1 -P unreal/Tests/reimport.py
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie unreal/Tests/simulation.cpp -o build/rules
./build/rules
```

O [workflow manual](../.github/workflows/orla-check.yml) testa o catálogo, as regras isoladas com MSVC e a sintaxe do PowerShell num runner público padrão. Ele não possui cópia do Editor nem produz o jogo.
