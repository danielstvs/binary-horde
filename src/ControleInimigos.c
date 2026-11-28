#include "ControleInimigos.h"

void gerarInimigos( Jogo *jogo ) {
    while ( jogo->acumuladorNascInimigos >= 1.0f &&
            jogo->qtdInimigosAtivos < QTD_MAX_INIMIGOS ) {

        // Escolha do tipo por tempo
        float t = jogo->tempoDecorrido;
        int r = GetRandomValue( 0, 99 );
        TipoInimigo tipo = INIMIGO_NORMAL;
        if ( t > 20.0f && r < 30 )  tipo = INIMIGO_RAPIDO;
        if ( t > 45.0f && r >= 90 ) tipo = INIMIGO_TANQUE;

        // Array denso → append direto
        jogo->inimigo[jogo->qtdInimigosAtivos] =
            criarInimigo( jogo->jogador.posicao, tipo, jogo->contIdInimigos);
        jogo->contIdInimigos += 1;
        jogo->qtdInimigosAtivos++;
        jogo->acumuladorNascInimigos -= 1.0f;
        
    }
}

void atualizaInimigosAtivos( Inimigo *inimigos, Vector2 posJogador, int qtdAtivos, float delta ) {
    for ( int i = 0; i < qtdAtivos; i++ ) {
        atualizarPosInimigo( &inimigos[i], posJogador, delta );
    }
}

void desenhaInimigosAtivos( Inimigo *inimigos, int qtdAtivos ) {
    for ( int i = 0; i < qtdAtivos; i++ )
        desenharInimigo( &inimigos[i] );
}