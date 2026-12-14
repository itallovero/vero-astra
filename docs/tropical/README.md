# Orla Tropical · VERO CITY 1.1.0

[Jogar no navegador](https://itallovero.github.io/vero-astra/play/) · [Windows, ZIP Web e hashes](https://github.com/itallovero/vero-astra/releases/tag/v1.1.0) · [Vídeo do jogo](../../site/demo.mp4) · [Código](../../src/)

Esta atualização da linha V2 compartilha o jogo em C++ entre Windows e Web. A direção visual explora o litoral brasileiro no fim de tarde. A referência de época é o mundo aberto urbano dos anos 2000. A arte é estilizada e a cidade tem escala limitada. O [projeto separado de Unreal Engine](../../unreal/) continua em desenvolvimento.

## Onde começar

- Entre no Uno com **F**. Abra o mapa com **M**, selecione **Sprint da Ponte** e confirme com **Enter**. O primeiro arco fica na avenida ao lado da Astra Motors. Passe por ele de carro ou moto para iniciar o cronômetro. Alterne as faixas, siga os sete arcos restantes e termine em até 38 segundos para ganhar $1300. O melhor tempo fica no save local.
- A pé, procure os três quiosques perto da ciclovia. Use **E** no balcão para recuperar até 25 de vida por $20. Com a vida cheia, o saldo fica intacto.
- **C** alterna a câmera, **P** pausa, **H** abre os controles, **F2** oculta as informações e **B** roda o benchmark. Use teclado e mouse.
- Se já houver um save, o jogo recupera sua posição anterior. As duas edições guardam o progresso separadamente. O campo de recorde é opcional para permitir a leitura do formato VC4 anterior.

## Cenas renderizadas

As capturas saem do jogo nativo com o perfil Ultra em 1600 × 900. Os pontos de partida foram mantidos e a distância da câmera foi revista. Horário, trânsito e posição de personagens podem variar.

| Cena | 1.0.0 | 1.1.0 |
|---|---|---|
| Calçadão | ![Avenida anterior](antes/orla.webp) | ![Mosaico, letreiros e quiosque](../../site/orla.webp) |
| Uno | ![Hatch anterior](antes/front.webp) | ![Carroceria, escada e vidros novos](../../site/front.webp) |
| Volante | ![Painel anterior](antes/cockpit.webp) | ![Cabine atual](../../site/cockpit.webp) |
| Avenida | ![Astra anterior](antes/drive.webp) | ![Astra na nova orla](../../site/drive.webp) |
| Praia | ![Praia anterior](antes/pier.webp) | ![Quiosque perto da roda-gigante](../../site/pier.webp) |
| Chuva | ![Noite anterior](antes/rain.webp) | ![Noite atual](../../site/rain.webp) |

![Largada do Sprint da Ponte](../../site/sprint.webp)

O vídeo é uma sequência de 360 quadros de jogo com entradas programadas, gravada sem áudio a 1024 × 576 e codificada a 24 FPS. Foi renderizada quadro a quadro. A velocidade de reprodução não mede o desempenho.

## Arte e simulação

As malhas de [Viajante e Uno](../v3/ATIVOS.md) foram convertidas dos FBX do projeto, com níveis próprios para navegador e desktop. O protagonista usa 15 juntas e duas influências por vértice no jogo. A versão Web tem 17.644 triângulos no personagem e 18.023 na carroceria próxima do Uno. A versão nativa tem 33.932 e 34.660 respectivamente, além das portas e rodas separadas. A compilação comum usa os arquivos prontos. Para regenerar os adicionais a partir da raiz, use Blender 4.3.2.

```sh
blender -b -t 4 --python-exit-code 1 -P tools/tropical.py
sha256sum -c assets/SHA256SUMS
make -j2 linux web windows
build/city --test
```

[Instruções de compilação e dependências](../../README.md) · [Créditos](../../licenses/ART.txt)

As seis fachadas comerciais receberam andares com varandas e letreiros. Os andares superiores são cenográficos. O calçadão ganhou ondas em pedra, ciclovia, guarda-sóis e balcões com atendentes. Há ruído de mar e chuva sintetizado. Os pedestres variam o ritmo, param e desviam de quem caminha. O trânsito preserva as categorias e cores geradas, inclusive depois de um alerta. Colisões, animações, comportamento dos motoristas e pedestres continuam simplificados. Pode haver sobreposição de pessoas com objetos e transições visíveis de nível de detalhe.

## Verificação e desempenho

O ambiente de desenvolvimento usou renderização por software no Linux. A suíte de simulação tem 50 verificações, inclusive um trajeto contínuo com direção e acelerador, em pista sem tráfego. O [log nativo](simulacao.txt) e o [log Windows via Wine](windows-wine.txt) registram o resultado. O teste de navegador cobre início, entrada no carro, câmera, movimento e persistência. O teste de distribuição confere o layout da página em duas larguras, o vídeo e a comparação.

A configuração automática escolhe Ultra e resolução adaptativa para uma RTX 4060 identificada pelo driver, com pelo menos 7.500 MiB de vídeo e 14.200 MiB de RAM detectados. O jogo inicia em 1920 × 1080 sem bordas em monitores dessa resolução e em janela 1080p em monitores maiores nas duas dimensões. Um perfil manual salvo tem prioridade. Essa combinação é um alvo para o PC informado, sem medição em uma RTX 4060 física ou garantia de 60 FPS. A verificação de instalação em Windows Server pelo fluxo de publicação não mede desempenho gráfico no Windows 10 ou 11.
