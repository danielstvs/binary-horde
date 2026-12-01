#include "Jogo.h"
#include "Camera.h"
#include "ControleInimigos.h"
#include "ControleColisoes.h"
#include "Armas.h"
#include "Progressao.h"
#include "GradeEspacial.h"
#include "FilaEventos.h"
#include "PilhaEstados.h"
#include "Util.h"

#include "raylib.h"
#include "raymath.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 *  Funções auxiliares.
 */
static void agendarProximoChefe( Jogo *jogo, int nivel ) {
    Evento e = {
        .tempoAlvo  = jogo->tempoDecorrido + INTERVALO_CHEFE_SEGUNDOS,
        .tipo       = EVENTO_CHEFE,
        .parametro  = nivel
    };
    agendarEvento( &jogo->filaEventos, e );
}

static void spawnChefe( Jogo *jogo, int nivel ) {
    if ( jogo->qtdInimigosAtivos >= QTD_MAX_INIMIGOS ) return;

    jogo->inimigo[jogo->qtdInimigosAtivos] =
        criarChefe( jogo->jogador.posicao,
                    jogo->contIdInimigos,
                    jogo->tempoDecorrido,
                    nivel );

    jogo->contIdInimigos++;
    jogo->qtdInimigosAtivos++;
    jogo->chefeAtual = nivel;

    // Agenda o próximo chefe
    agendarProximoChefe( jogo, nivel + 1 );
}

Jogo *criarJogo( void ) {
    Jogo *jogo = (Jogo*) calloc( 1, sizeof( Jogo ) );
    jogo->jogador = criarJogador();
    jogo->camera = criarCamera();
    jogo->velSuavidadeCamera = 8.0f;

    inicializarProgressao( &jogo->progressao );
    inicializarFilaEventos( &jogo->filaEventos );
    inicializarPilhaEstados( &jogo->pilhaEstados );
    empilharEstado( &jogo->pilhaEstados, ESTADO_RODANDO );

    // Primeiro chefe aos 3 min
    agendarProximoChefe( jogo, 1 );

    return jogo;
}

static void reiniciarJogo( Jogo *jogo ) {
    jogo->jogador = criarJogador();
    jogo->qtdInimigosAtivos = 0;
    jogo->qtdProjeteis = 0;
    jogo->killCount = 0;
    jogo->chefeAtual = 0;
    jogo->tempoDecorrido = 0.0f;
    jogo->acumuladorNascInimigos = 0.0f;

    inicializarProgressao( &jogo->progressao );
    inicializarFilaEventos( &jogo->filaEventos );
    limparPilhaEstados( &jogo->pilhaEstados );
    empilharEstado( &jogo->pilhaEstados, ESTADO_RODANDO );

    agendarProximoChefe( jogo, 1 );
}

/**
 *  Loop de Jogo.
 */
void atualizarJogo( Jogo *jogo, float delta ) {
    EstadoJogo topo;
    if ( !topoEstado( &jogo->pilhaEstados, &topo ) ) return;

    // LEVEL UP
    if ( topo == ESTADO_LEVEL_UP ) {
        int escolha = -1;
        if ( IsKeyPressed( KEY_ONE ) )   escolha = 0;
        if ( IsKeyPressed( KEY_TWO ) )   escolha = 1;
        if ( IsKeyPressed( KEY_THREE ) ) escolha = 2;

        if ( escolha >= 0 ) {
            aplicarUpgrade( jogo->progressao.opcoes[escolha],
                            &jogo->jogador, jogo->progressao.armaSorteada );
            desempilharEstado( &jogo->pilhaEstados );
        }
        return;
    }

    // GAME OVER
    if ( topo == ESTADO_GAME_OVER ) {
        if ( IsKeyPressed( KEY_R ) ) {
            reiniciarJogo( jogo );
        }
        return;
    }

    // RODANDO
    jogo->tempoDecorrido += delta;
    /**
     * jogo->acumuladorNascInimigos += TAXA_INIMIGO_POR_SEGUNDO * delta;
     * Estava muito difícil usando um acumulador fixo o tempo todo.
     * Testar se o aumento gradual funciona.
     * 
     */
    float taxa = 2.0f + 0.25f * jogo->tempoDecorrido;
    if ( taxa > TAXA_INIMIGO_POR_SEGUNDO ) taxa = TAXA_INIMIGO_POR_SEGUNDO;
    jogo->acumuladorNascInimigos += taxa * delta;

    atualizarJogador( &jogo->jogador, delta );
    moverCamera( &jogo->camera, &jogo->jogador, jogo->velSuavidadeCamera, delta );
    if ( jogo->jogador.tempoInvulneravel > 0.0f ) 
        jogo->jogador.tempoInvulneravel -= delta;

    gerarInimigos( jogo );

    // Processa fila de eventos
    Evento ev;
    while ( desenfileirarSePronto( &jogo->filaEventos, jogo->tempoDecorrido, &ev ) ) {
        if ( ev.tipo == EVENTO_CHEFE ) {
            spawnChefe( jogo, ev.parametro );
        }
    }

    atualizarArmas( jogo->jogador.armas,
                    jogo->jogador.posicao,
                    jogo->jogador.ultimaDirecao,
                    jogo->projeteis,
                    &jogo->qtdProjeteis,
                    jogo->inimigo,
                    jogo->qtdInimigosAtivos,
                    delta );

    atualizarProjeteis( jogo->projeteis, &jogo->qtdProjeteis, jogo->jogador.posicao, delta );
    atualizaInimigosAtivos( jogo->inimigo, jogo->jogador.posicao, jogo->qtdInimigosAtivos, delta );
    reconstruirGrade( &jogo->grade, jogo->inimigo, jogo->qtdInimigosAtivos, jogo->jogador.posicao );

    int inimigosAntes = jogo->qtdInimigosAtivos;
    verificarColisoesProjeteis( jogo->projeteis,
                                jogo->qtdProjeteis,
                                jogo->inimigo,
                                &jogo->qtdInimigosAtivos,
                                &jogo->progressao,
                                &jogo->grade );
    jogo->killCount += ( inimigosAntes - jogo->qtdInimigosAtivos );

    verificarColisaoJogadorInimigos( &jogo->jogador, jogo->inimigo, jogo->qtdInimigosAtivos, &jogo->grade );
    compactarProjeteis( jogo->projeteis, &jogo->qtdProjeteis );
    atualizarOrbsXP( &jogo->progressao, &jogo->jogador, delta );

    // Teste de ganho de nível do jogador
    if ( jogo->jogador.xp >= jogo->jogador.xpProximo ) {
        jogo->jogador.nivel++;
        jogo->jogador.xp -= jogo->jogador.xpProximo;
        jogo->jogador.xpProximo = (int)( jogo->jogador.xpProximo * 1.4f ) + 2;
        sortearUpgrades( &jogo->progressao, &jogo->jogador );
        empilharEstado( &jogo->pilhaEstados, ESTADO_LEVEL_UP );
    }

    // Teste se jogador morreu
    if ( jogo->jogador.pontosVida <= 0.0f ) {
        jogo->jogador.pontosVida = 0.0f;
        empilharEstado( &jogo->pilhaEstados, ESTADO_GAME_OVER );
    }
}

/**
 *  Desenho
 */
void desenharJogo( Jogo *jogo ) {
    BeginDrawing();
    ClearBackground( WHITE );

    BeginMode2D( jogo->camera );
        desenharOrbsXP( &jogo->progressao );
        desenharProjeteis( jogo->projeteis, jogo->qtdProjeteis );
        desenharJogador( &jogo->jogador );
        desenhaInimigosAtivos( jogo->inimigo, jogo->qtdInimigosAtivos );
    EndMode2D();

    // Informações na tela
    DrawText( TextFormat( "Nivel %d  XP %d/%d", jogo->jogador.nivel,
                          jogo->jogador.xp, jogo->jogador.xpProximo ),
              10, 30, 20, BLACK );
    DrawText( TextFormat( "Kills: %d", jogo->killCount ), 10, 55, 20, BLACK );
    DrawText( TextFormat( "Tempo: %.1fs", jogo->tempoDecorrido ),
              10, 80, 20, BLACK );

    float xpRatio = (float)jogo->jogador.xp / jogo->jogador.xpProximo;
    if ( xpRatio > 1.0f ) xpRatio = 1.0f;
    DrawRectangle( 10, 105, 200, 8, DARKGRAY );
    DrawRectangle( 10, 105, (int)(200 * xpRatio), 8, YELLOW );

    // Desenho dos estados do Jogo.
    EstadoJogo topo;
    if ( topoEstado( &jogo->pilhaEstados, &topo ) ) {
        if ( topo == ESTADO_LEVEL_UP ) {
            desenharMenuLevelUp( &jogo->progressao );
        } else if ( topo == ESTADO_GAME_OVER ) {
            DrawRectangle( 0, 0, GetScreenWidth(), GetScreenHeight(),
                           (Color){ 0, 0, 0, 180 } );
            DrawText( "GAME OVER", GetScreenWidth()/2 - 150,
                      GetScreenHeight()/2 - 80, 60, RED );
            DrawText( TextFormat( "Sobreviveu %.1f s", jogo->tempoDecorrido ),
                      GetScreenWidth()/2 - 120, GetScreenHeight()/2 + 10, 24, WHITE );
            DrawText( TextFormat( "Kills: %d", jogo->killCount ),
                      GetScreenWidth()/2 - 60, GetScreenHeight()/2 + 45, 24, WHITE );
            DrawText( "Pressione R para reiniciar",
                      GetScreenWidth()/2 - 160, GetScreenHeight()/2 + 90, 20, LIGHTGRAY );
        }
    }

    //DrawFPS( 5, 5 );
    EndDrawing();
}

void destruirJogo( Jogo *jogo ) {
    free( jogo );
}