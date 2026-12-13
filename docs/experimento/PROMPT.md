# VERO CITY — Reconstrucao grafica e pipeline de assets
Repositorio exclusivo: https://github.com/itallovero/vero-astra
Preserve gameplay funcional, saves e publicacao web/desktop. Crie branch de trabalho e capture baseline antes de alterar. Orcamento adicional zero. Este pacote contem especificacoes e catalogo de fontes, nao meshes baixados.

## Objetivo
Substituir geometria provisoria visivelmente facetada por assets realistas licenciados. Nao resolver apenas com bloom, DLSS, filtros ou aumento de resolucao. Inspecione o codigo existente e determine se o problema e mesh simplificado, normais, triangulacao, LOD, shader ou iluminacao. Corrija normais, tangentes, UVs e smoothing sem apagar detalhes estruturais.

## Pipeline
Leia CATALOGO.csv. Obtenha assets gratuitos das fontes oficiais, confirme a licenca de cada arquivo e registre URL, autor, licenca, hash, formato e permissao de redistribuicao. Nao copie assets de GTA/CSGO ou outros jogos comerciais. Nao automatize acesso autenticado contra termos. Assets sem permissao de redistribuicao de fontes nao entram no repositorio publico. Importe para Blender quando necessario, normalize escala em metros, eixos, pivots, materiais PBR e rig. Exporte GLB para web e formatos nativos para desktop. Gere LODs, colisoes simplificadas, texturas comprimidas e variantes de qualidade. Preserve os arquivos originais permitidos em area separada. Nao use imagens conceituais como geometria.

## Escopo
Personagens: anatomia realista, roupas, cabelo, rostos variados, rig humanoide, blend trees, IK de pes e maos, idle, andar, correr, sprint, salto, agachar, sentar, entrar/sair de carro, interacao, nado e animacoes ficticias de combate. Equipamentos virtuais: modelos externos licenciados e animacoes artisticas de equipar, guardar, inspecionar e recarregar em primeira e terceira pessoa, com timing responsivo inspirado em FPS, sem copiar assets ou clipes proprietarios.
Veiculos: Uno branco com escada, esportivos, sedans, utilitarios, onibus, motos, avioes, helicopteros, lanchas, barcos e jet skis. Rodas, portas, volante, suspensao, helices, rotores e lemes com pivots independentes. Anime por estado de simulacao. Preserve danos localizados e fisica existente; use malhas de colisao separadas.
Mundo: fachadas detalhadas, interiores, mobiliario, postes, sinalizacao, vegetacao, calcadas, praias e terreno. Materiais PBR com albedo, normal, roughness, metallic e AO conforme apropriado. Ceu HDRI, sol direcional, atmosfera, nuvens, ciclo temporal coerente, exposicao e sombras. Agua com ondas animadas, normais em movimento, Fresnel, reflexos, espuma, profundidade, refracao e esteiras conforme capacidade da engine. Audio ambiental, motores e efeitos licenciados.

## Integracao e desempenho
Priorize uma vertical slice da orla com protagonista, Uno, supercarro, vegetacao e agua; compare capturas identicas antes/depois. So depois expanda ao mapa. Web: GLB, KTX2/Basis quando suportado, LOD, instancing, streaming e perfis de qualidade. Desktop: assets de maior detalhe e tecnologias GPU realmente suportadas. Nao introduza botoes falsos de DLSS/FG. Nao force uma engine sem avaliar o custo de migracao. Teste interacoes, colisoes, animacoes, FPS e memoria. Registre falhas e resultados reais. Se a fonte exigir login ou permissao, use alternativa legitima ou informe o bloqueio.

## Entrega
Atualize o repositorio oficial e GitHub Pages apos testes; publique build Windows funcional via Releases quando viavel. Inclua screenshots reais, manifesto de licencas, lista de assets efetivamente integrados, relatorio de comparacao e pendencias. Nao declare realismo AAA garantido. Preserve as regras originais do experimento e registre esta nova intervencao humana como fase separada do teste de prompt unico.
