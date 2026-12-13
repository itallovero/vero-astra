# VERO CITY • ASTRA 1.0.0

Experimento independente do VERO LABS. Explore a cidade costeira, dirija o Uno de escada vermelha, aceite três contratos e visite seis lojas. Há trânsito, pedestres, patrulhas fictícias, danos por contato e economia local. A direção é arcade e a arte é 3D estilizada. A reconstrução da Orla inclui personagens com esqueleto, esportivos adaptados, natação, uma moto, marina, aeronaves de cenário e novos interiores. [Créditos dos modelos](https://github.com/itallovero/vero-astra/blob/v1.0.0/licenses/ART.txt).

- **Windows x64** — Extraia o ZIP portátil e execute `VERO-CITY.exe`, ou abra o instalador para copiar o jogo para a pasta de programas do usuário e criar o atalho no menu Iniciar. Requer OpenGL 3.3 e driver compatível. O executável e o instalador não têm assinatura digital. Verifique os hashes em `SHA256SUMS.txt`.
- **Web** — Sirva a pasta extraída por HTTP, com `.wasm` em `application/wasm`. A página `play/` carrega o mesmo jogo em WebGL 2 com WebAssembly. Use um navegador moderno com aceleração gráfica e teclado e mouse.
- **Controles** — F entra e sai. E interage. M abre contratos. P pausa. H mostra os controles. B inicia o benchmark. A gravação é local, sem sincronização.
- **Limitações** — Mapa delimitado, simulação simplificada e cenários procedurais. Instalação e simulação verificadas em Windows Server 2022. Gráficos avaliados por software com Wine e Mesa. Não há validação de jogabilidade no Windows 10 ou 11, em GPU física ou de 60 FPS na RTX 4060. Confira o relatório de aceite e as licenças no repositório.
