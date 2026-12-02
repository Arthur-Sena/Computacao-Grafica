# Space Invaders em C

O núcleo (`game.c`) é independente da plataforma e roda no backend de teste do PC ou no Riscplay Studio.

## Teste local

Com GCC e Make instalados:

```sh
make test
```

O teste usa entradas automatizadas para confirmar que a partida começa, os inimigos podem ser atingidos e uma partida ociosa termina.

## Compilar no Riscplay Studio

1. Gere todos os PNGs prontos para a PPU com `python generate_pixels.py`.
2. No Studio, crie um projeto e importe `main.c`, `game.c`, `game.h`, `platform.h`, `platform_riscplay.c` e `sprites.h`.
3. No painel **Assets**, importe todos os PNGs de `assets/`. Se os assets antigos já estiverem no projeto, remova-os antes de importar a nova pasta para evitar nomes repetidos. O Studio gera os símbolos `PIXEL_*`, `SPRITE_*`, `DIGIT_*` e `SHIELD_*` usados pelo código.
4. Compile com **Ctrl+Enter**. Salve o projeto `.riscplay.json` para preservar fontes e assets.

O backend usa sprites nativos da PPU para inimigos, nave, tiros, explosões, escudos e dígitos. As imagens são ampliadas em 1,5× para preencher uma área 4:3 de 240×180 no centro da tela 320×180, mantendo o desenho pixelado. O fundo usa o índice preto da paleta Riscplay e a lógica segue a 160×120, como no HTML.

Ao iniciar, o jogo toca uma trilha chiptune original em loop. Ela usa o canal de pulso 1 e o canal triangular; os efeitos sonoros continuam no canal de pulso 2.

O backend Riscplay requer os 51 PNGs importados para que o Studio gere `generated_assets.h`. O teste PC não precisa desses assets.
