# Block Story 14.5.6 — pesquisa para portabilidade

Este documento registra descobertas já obtidas nos artefatos de análise. Não substitui a análise pendente nem prova que os sistemas já foram reimplementados.

## Base Android analisada

- Unity/IL2CPP, ARM64, biblioteca nativa stripped.
- global-metadata.dat: versão 107.
- Inventário: 14.986 definições de tipos/classes, 93.328 métodos, 63.708 campos, 17.410 propriedades e 5.550 referências de interface.
- A biblioteca ARM64 não pode ser executada no Xbox 360 PowerPC Xenon. Metadata, assinaturas e dependências servem como especificação para reimplementação.

## Terrain e interfaces

- Il2CppClass.interfaceOffsets foi identificado em +0x98; contagem em +0x12E; início de vtable em +0x138.
- Registros de interface têm stride 0x10; cada VirtualInvokeData ocupa 0x10 bytes.
- A rotina consumidora compara interfaceType, obtém offset e resolve o par de chamada virtual.
- O construtor/populador da tabela de offsets concorda com o layout observado no consumidor.
- PriorityWorld implementa IWorld com offset 4.
- FSWorldPersistence e MemoryWorldPersistence implementam IWorldPersistence com offset 4.

## Gameplay / AI / Multiplayer

- O inventário v107 e cruzamentos de assinatura v113–v118 catalogaram relações.
- AI: PathNavigation, SimpleAvoidNavigation e WallCrawlNavigation aparecem associados a INavigationProvider; divergências de slot exigem confirmação por thunk/caminho concreto.
- AI behavior tree: Composite, Selector e Sequence aparecem associados às formas genérica e não genérica de IEnumerable.
- Multiplayer: classes de enum e métodos de protocolo/sincronização aparecem nos callsites atribuídos.
- v118: 11.473 padrões estáticos de despacho de interface foram localizados; 883 sites foram atribuídos a funções nativas e 882 são alcançáveis no CFG limitado.
- v119: 242 callsites atribuídos a AI/Multiplayer foram examinados; 4 AI e 238 Multiplayer. Foram recuperadas 187 referências de cache e 55 permaneceram sem fonte.
- Entre 187 referências rastreadas, o cruzamento preliminar apontou 1 método candidato de interface (IWorldPersistence.Load) e 186 referências a métodos de classes. Isso ainda não confirma o caminho final de despacho.

## Pendências obrigatórias

1. Decodificar os 55 callsites sem referência recuperada.
2. Confirmar se IWorldPersistence.Load usa despacho de interface no callsite observado.
3. Resolver o tipo concreto do receptor e o interfaceType em cada callsite relevante.
4. Separar despacho de interface genuíno de caminhos virtuais/fallback.
5. Cruzar receptores concretos com offsets de interface e slots de vtable.
6. Identificar e validar os thunks reais, inclusive casos AI com divergência de slots.
7. Fechar o grafo de chamadas e a ordem de reescrita, mantendo Terrain, Gameplay, AI e Multiplayer.

## Política de evidência

- Candidato não significa confirmado.
- Nenhum thunk é declarado identificado apenas por alinhamento de slot.
- Nenhum sistema Android é considerado portado até existir implementação Xenon e teste.
- Os binários originais não são copiados para este repositório.

## Marcos

- M0: inicialização LibXenon, vídeo/console e polling do controle.
- M1: entrada, loop de jogo e renderização Xenos.
- M2: terreno em blocos, câmera e personagem.
- M3: camadas Terrain/Gameplay/AI e interfaces confirmadas.
- M4: Multiplayer e demais sistemas após fechar dependências.
