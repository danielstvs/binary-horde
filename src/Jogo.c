#include "Jogo.h"
#include "Camera.h"
#include "ControleInimigos.h"
#include "ControleColisoes.h"
#include "Armas.h"
#include "Progressao.h"
#include "Util.h"

#include "raylib.h"
#include "raymath.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Jogo *criarJogo( void ) {
    Jogo *jogo = (Jogo*) calloc( 1, sizeof( Jogo ) );
    jogo->jogador = criarJogador();
    jogo->camera = criarCamera();
    jogo->velSuavidadeCamera = 8.0f;
    jogo->estado = JOGO_RODANDO;
    inicializarProgressao( &jogo->progressao );
    return jogo;
}

static void reiniciarJogo( Jogo *jogo ) {
    jogo->jogador = criarJogador();
    jogo->qtdInimigosAtivos = 0;
    jogo->qtdProjeteis = 0;
    inicializarProgressao( &jogo->progressao );
    jogo->killCount = 0;
    jogo->tempoDecorrido = 0.0f;
    jogo->acumuladorNascInimigos = 0.0f;
    jogo->estado = JOGO_RODANDO;
}

void atualizarJogo( Jogo *jogo, float delta ) {
    // ---------- LEVEL UP (pausa tudo) ----------
    if ( jogo->estado == JOGO_LEVEL_UP ) {
        int escolha = -1;
        if ( IsKeyPressed( KEY_ONE ) )   escolha = 0;
        if ( IsKeyPressed( KEY_TWO ) )   escolha = 1;
        if ( IsKeyPressed( KEY_THREE ) ) escolha = 2;

        if ( escolha >= 0 ) {
            aplicarUpgrade( jogo->progressao.opcoes[escolha],
                            &jogo->jogador, jogo->progressao.armaSorteada );
            jogo->estado = JOGO_RODANDO;
        }
        return;
    }

    // ---------- GAME OVER ----------
    if ( jogo->estado == JOGO_GAME_OVER ) {
        if ( IsKeyPressed( KEY_R ) ) reiniciarJogo( jogo );
        return;
    }

    // ---------- RODANDO ----------
    jogo->tempoDecorrido = GetTime();
    jogo->acumuladorNascInimigos += TAXA_INIMIGO_POR_SEGUNDO * delta;

    atualizarJogador( &jogo->jogador, delta );
    moverCamera( &jogo->camera, &jogo->jogador, jogo->velSuavidadeCamera, delta );
    jogo->jogador.tempoInvulneravel -= delta;

    gerarInimigos( jogo );

    atualizarArmas( jogo->jogador.armas,
                    jogo->jogador.posicao, jogo->jogador.ultimaDirecao,
                    jogo->projeteis, &jogo->qtdProjeteis,
                    jogo->inimigo, jogo->qtdInimigosAtivos,
                    delta );

    atualizarProjeteis( jogo->projeteis, &jogo->qtdProjeteis,
                        jogo->jogador.posicao, delta );

    atualizaInimigosAtivos( jogo->inimigo, jogo->jogador.posicao,
                            jogo->qtdInimigosAtivos, delta );

    // Colisões: dano em inimigos + swap-and-pop
    int inimigosAntes = jogo->qtdInimigosAtivos;
    verificarColisoesProjeteis( jogo->projeteis, jogo->qtdProjeteis,
                                 jogo->inimigo, &jogo->qtdInimigosAtivos,
                                 &jogo->progressao );
    jogo->killCount += ( inimigosAntes - jogo->qtdInimigosAtivos );

    verificarColisaoJogadorInimigos( &jogo->jogador, jogo->inimigo,
                                      jogo->qtdInimigosAtivos );

    // Compacta projéteis no fim do frame
    compactarProjeteis( jogo->projeteis, &jogo->qtdProjeteis );

    atualizarOrbsXP( &jogo->progressao, &jogo->jogador, delta );

    // Level up?
    if ( jogo->jogador.xp >= jogo->jogador.xpProximo ) {
        jogo->jogador.nivel++;
        jogo->jogador.xp -= jogo->jogador.xpProximo;
        jogo->jogador.xpProximo = (int)( jogo->jogador.xpProximo * 1.4f ) + 2;
        sortearUpgrades( &jogo->progressao, &jogo->jogador );
        jogo->estado = JOGO_LEVEL_UP;
    }

    // Game over?
    if ( jogo->jogador.pontosVida <= 0.0f ) {
        jogo->jogador.pontosVida = 0.0f;
        jogo->estado = JOGO_GAME_OVER;
    }
}

void desenharJogo( Jogo *jogo ) {
    BeginDrawing();
    ClearBackground( WHITE );

    BeginMode2D( jogo->camera );
        desenharOrbsXP( &jogo->progressao );
        desenharProjeteis( jogo->projeteis, jogo->qtdProjeteis );
        desenharJogador( &jogo->jogador );
        desenhaInimigosAtivos( jogo->inimigo, jogo->qtdInimigosAtivos );
    EndMode2D();

    // ---------- HUD ----------
    DrawText( TextFormat( "Nivel %d  XP %d/%d", jogo->jogador.nivel,
                          jogo->jogador.xp, jogo->jogador.xpProximo ),
              10, 30, 20, BLACK );
    DrawText( TextFormat( "Kills: %d", jogo->killCount ), 10, 55, 20, BLACK );

    float xpRatio = (float)jogo->jogador.xp / jogo->jogador.xpProximo;
    if ( xpRatio > 1.0f ) xpRatio = 1.0f;
    DrawRectangle( 10, 80, 200, 8, DARKGRAY );
    DrawRectangle( 10, 80, (int)(200 * xpRatio), 8, YELLOW );

    // ---------- Estados ----------
    if ( jogo->estado == JOGO_LEVEL_UP ) {
        desenharMenuLevelUp( &jogo->progressao );
    } else if ( jogo->estado == JOGO_GAME_OVER ) {
        DrawRectangle( 0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 0, 0, 0, 180 } );
        DrawText( "GAME OVER", GetScreenWidth()/2 - 150, GetScreenHeight()/2 - 80, 60, RED );
        DrawText( TextFormat( "Sobreviveu %.1f s", jogo->tempoDecorrido ),
                  GetScreenWidth()/2 - 120, GetScreenHeight()/2 + 10, 24, WHITE );
        DrawText( TextFormat( "Kills: %d", jogo->killCount ),
                  GetScreenWidth()/2 - 60, GetScreenHeight()/2 + 45, 24, WHITE );
        DrawText( "Pressione R para reiniciar",
                  GetScreenWidth()/2 - 160, GetScreenHeight()/2 + 90, 20, LIGHTGRAY );
    }

    DrawFPS( 5, 5 );
    EndDrawing();
}

void destruirJogo( Jogo *jogo ) {
    free( jogo );
}