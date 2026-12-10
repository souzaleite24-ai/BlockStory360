# BlockStory360

Primeiro núcleo homebrew para Xbox 360 RGH/JTAG, baseado em LibXenon. Este repositório é uma base de portabilidade; não contém o jogo Android original nem declara uma conversão completa.

## Estado atual

- [x] Repositório e estrutura inicial
- [x] Aplicação mínima LibXenon: inicialização de vídeo/console e polling USB do controle
- [x] Primeira compilação ELF32 validada no GitHub Actions (Build #3)
- [ ] Teste 3D Xenos: cubo com buffers de vértices/índices, shaders e rotação; compilação em validação
- [x] Pipeline GitHub Actions para compilar `blockstory360.elf32`
- [x] Documentação das descobertas da análise IL2CPP v107–v119
- [ ] Mundo de blocos com malha/chunks; o cubo atual é apenas um teste da GPU
- [ ] Movimento do personagem e câmera
- [ ] Decodificação dos 55 callsites sem referência
- [ ] Confirmação de receptor/interfaceType e identificação de thunks
- [ ] Portabilidade dos sistemas Terrain, Gameplay, AI e Multiplayer
- [ ] Teste físico em console RGH/JTAG

## Compilar

O workflow `Build LibXenon` gera `blockstory360.elf32` para iniciar pelo XeLL. O workflow `Build XEX 3D test` usa o XSDK para produzir `default.xex`, um teste 3D independente com cubo texturizado, para iniciar pelo Aurora/FSD em console RGH/JTAG. Esse XEX é um teste de compatibilidade gráfica e inicialização, não uma conversão automática do ELF LibXenon nem o jogo Block Story.

## Executar no console

Para o ELF32 LibXenon, use XeLL Reloaded e o nome `xenon.elf` na raiz do USB FAT32. Para o teste XEX, extraia o artefato `BlockStory360-XEX-3D-Test` e coloque `default.xex` em uma pasta no HDD/USB do Xbox; abra pelo Aurora/FSD. O XEX só será considerado pronto depois que o workflow validar o formato e o teste for executado no console.

## Pesquisa do Block Story

Consulte `docs/REVERSE_ENGINEERING_STATUS.md`. Os binários Android originais são usados como referência de engenharia reversa e não são redistribuídos neste repositório.

## Referências

- LibXenon: https://github.com/Free60Project/libxenon
- Exemplos oficiais: https://github.com/Free60Project/xenon-examples


Build environment: GitHub Actions sets `DEVKITXENON=/usr/local/xenon` and adds the LibXenon toolchain directories to `PATH` before invoking `make`.
