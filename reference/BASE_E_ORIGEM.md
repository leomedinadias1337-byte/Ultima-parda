# Base técnica e procedência

O arquivo `Source_Original_Xenon.zip` preserva byte a byte o ZIP original recebido para o port Xbox 360. Ele é mantido como referência reversível e histórico.

A pasta `src/` e os Makefiles deste pacote usam a linha C99 evoluída do próprio projeto, com renderer de software, backend X11 e backend libXenon. A campanha linear de 14 dias foi incorporada na evolução da base. O pacote não substitui o projeto por HTML5, Unity, Unreal ou uma reconstrução sem relação com o código original.

A inclusão do ZIP original não significa que o backend atual esteja validado em um console. Para liberar um binário Xbox é necessário compilar com uma instalação compatível de devkitXenon/libXenon e testar o resultado em hardware real.
