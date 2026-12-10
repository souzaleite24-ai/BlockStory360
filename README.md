# BlockStory360

Primeiro núcleo homebrew para Xbox 360 RGH/JTAG, baseado em LibXenon. Este repositório é uma base de portabilidade; não contém o jogo Android original nem declara uma conversão completa.

## Estado atual

- [x] Repositório e estrutura inicial
- [x] Aplicação mínima LibXenon: inicialização de vídeo/console e polling USB do controle
- [x] Primeira compilação ELF32 validada no GitHub Actions (Build #3)
- [ ] Teste 3D Xenos: cubo com buffers de vértices/índices, shaders e rotação; compilação em validação
- [x] Pipeline GitHub Actions para compilar `blockstory360.elf32`
- [x] Documentação das descobertas da análise IL2CPP v107–v119
- [x] Primeiro terreno voxel nativo (grade 6×6) no alvo XEX; ainda é um protótipo gráfico, sem gameplay
- [ ] Movimento do personagem e câmera
- [ ] Decodificação dos 55 callsites sem referência
- [ ] Confirmação de receptor/interfaceType e identificação de thunks
- [ ] Portabilidade dos sistemas Terrain, Gameplay, AI e Multiplayer
- [ ] Teste físico em console RGH/JTAG

## Compilar

O workflow `Build LibXenon` gera `blockstory360.elf32` para iniciar pelo XeLL. O workflow `Build XEX 3D test` usa o XSDK para compilar o código próprio em `xex/voxel/` e produzir `default.xex`, um protótipo de terreno voxel 6×6 com rotação pelo analógico esquerdo, para iniciar pelo Aurora/FSD em console RGH/JTAG. O XEX ainda não contém o jogo Block Story original, personagens, física, chunks expansíveis ou sistemas IL2CPP; é o primeiro passo de um runtime nativo.

## Executar no console

Para o ELF32 LibXenon, use XeLL Reloaded e o nome `xenon.elf` na raiz do USB FAT32. Para o teste XEX, extraia o artefato `BlockStory360-XEX-3D-Test` e coloque `default.xex` em uma pasta no HDD/USB do Xbox; abra pelo Aurora/FSD. O XEX só será considerado pronto depois que o workflow validar o formato e o teste for executado no console.

## Pesquisa do Block Story

Consulte `docs/REVERSE_ENGINEERING_STATUS.md`. Os binários Android originais são usados como referência de engenharia reversa e não são redistribuídos neste repositório.

## Referências

- LibXenon: https://github.com/Free60Project/libxenon
- Exemplos oficiais: https://github.com/Free60Project/xenon-examples


Build environment: GitHub Actions sets `DEVKITXENON=/usr/local/xenon` and adds the LibXenon toolchain directories to `PATH` before invoking `make`.
