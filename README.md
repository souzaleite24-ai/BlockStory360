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

O workflow `Build LibXenon` usa a imagem `free60/libxenon:latest` e o Makefile oficial no estilo dos exemplos Free60. O primeiro artefato validado é `blockstory360.elf32`. O marco gráfico seguinte usa o exemplo 3D Xenos da Free60 como base técnica; ainda depende de compilação e teste no console.

## Executar no console

A rota documentada pelos exemplos Free60 é XeLL Reloaded: copie o ELF32 para a raiz de um USB FAT32 com o nome `xenon.elf` e inicialize pelo XeLL. Este primeiro alvo não é um `default.xex`; a geração de XEX exige uma etapa/ferramenta de empacotamento separada e validação específica.

## Pesquisa do Block Story

Consulte `docs/REVERSE_ENGINEERING_STATUS.md`. Os binários Android originais são usados como referência de engenharia reversa e não são redistribuídos neste repositório.

## Referências

- LibXenon: https://github.com/Free60Project/libxenon
- Exemplos oficiais: https://github.com/Free60Project/xenon-examples


Build environment: GitHub Actions sets `DEVKITXENON=/usr/local/xenon` and adds the LibXenon toolchain directories to `PATH` before invoking `make`.
