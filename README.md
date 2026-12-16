# BlockStory360

Primeiro núcleo homebrew para Xbox 360 RGH/JTAG, baseado em LibXenon/XSDK. Este repositório é uma base de portabilidade; não contém o jogo Android original nem declara uma conversão completa.

## Estado atual

- [x] Repositório e estrutura inicial
- [x] Aplicação mínima LibXenon: inicialização de vídeo/console e polling USB do controle
- [x] Pipeline GitHub Actions para compilar `blockstory360.elf32`
- [x] Primeiro teste XEX 3D com XSDK e shader Xenos
- [x] Protótipo de terreno voxel com escala de 1 metro por bloco
- [x] Chunk lógico de 32 x 32 metros
- [x] Região de visualização com 3 x 3 chunks (96 x 96 células) e geração determinística de superfície
- [x] Recentralização da região 3 x 3 quando o jogador atravessa limites de chunk (regera a malha visível; ainda sem cache/persistência por chunk)
- [x] Movimento básico por analógicos, salto, corrida, agachamento e alternância de câmera primeira/terceira pessoa (placeholder sem modelo de personagem)
- [x] Superfície oceânica separada da malha de terreno, com faixa de praia e transição gradual para terra firme
- [x] Variação inicial de materiais por célula: água, areia, grama, terra e pedra (cores provisórias)
- [ ] Fundo marinho, cavernas e camadas subterrâneas
- [ ] Edição de blocos, colisão, iluminação e salvamento
- [ ] Portabilidade dos sistemas Terrain, Gameplay, AI e Multiplayer do jogo original
- [ ] Compilação desta revisão com XSDK e teste físico no console RGH/JTAG

## Escala do mundo

A área-alvo é um quadrado de 8 km x 8 km (64 km²), com blocos de 1 m. O planejamento de superfície reserva aproximadamente 36 km² para terra, 12 km² para oceano e 16 km² para faixas costeiras/transição. Cavernas e fundo do mar serão volume adicional abaixo da superfície, não área extra no cálculo dos 64 km².

Cada chunk lógico mede 32 m x 32 m. A versão atual gera uma região de 3 x 3 chunks (96 m x 96 m) ao redor do chunk central, com alturas determinísticas. Isso é uma prova de geração e malha. O protótipo já desloca o jogador por entrada do controle e recentraliza a região 3 x 3 ao cruzar limites de chunk, com posição limitada ao quadrado de 8 km. A atualização ainda reconstrói a malha inteira da região; não há cache de chunks, salvamento de alterações ou blocos editáveis completos. A água já possui uma malha própria de superfície, e a faixa costeira/materialização ainda usa cores provisórias, sem texturas finais.

## Compilar

O workflow `Build LibXenon` gera `blockstory360.elf32` para iniciar pelo XeLL. O workflow `Build XEX 3D test` usa o XSDK para compilar `xex/voxel/` e produzir `default.xex`. O XEX ainda é um protótipo gráfico e não contém o jogo Block Story original, personagens, física, mundo completo ou sistemas IL2CPP.

## Executar no console

Para o ELF32 LibXenon, use XeLL Reloaded e o nome `xenon.elf` na raiz do USB FAT32. Para o teste XEX, extraia o artefato do workflow `Build XEX 3D test` e coloque `default.xex` em uma pasta no HDD/USB do Xbox; abra pelo Aurora/FSD. A compilação no GitHub Actions não substitui o teste físico no console.

## Pesquisa do Block Story

Consulte `docs/REVERSE_ENGINEERING_STATUS.md`. Os binários Android originais são usados como referência de engenharia reversa e não são redistribuídos neste repositório.

## Referências

- LibXenon: https://github.com/Free60Project/libxenon
- XSDK: https://github.com/xenosworks/xsdk
- Exemplos: https://github.com/Free60Project/xenon-examples
