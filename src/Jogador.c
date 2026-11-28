#include "Jogador.h"
#include "ControleColisoes.h"
#include "Jogo.h"

#include "raymath.h"

#define TAM_JOGADOR 48 // raio 24 ??? PQ CARALHOS ISSO?
#define VELOCIDADE_INICIAL 150
#define PV_INICIAL 100.0f
#define TEMP_INVULNERAVEL 1.0f

#define ESPACO_VAZIO 6 // Usado para o espaço entre o personagem e a barra de PV.

Jogador criarJogador( void ) {
    return (Jogador){
        .armas = {
            [0] = criarArma( GetRandomValue(0, QTD_TIPOS_ARMA - 1 ) ),
        },
        .posicao = (Vector2){ 
            GetScreenWidth() / 2.0f,
            GetScreenHeight() / 2.0f 
        },
        .direcao = Vector2Zero(),
        .ultimaDirecao = { 1.0f, 0.0f },

        .qtdArmasAtivas = 1,
        .nivel = 1,
        .xp = 0,
        .xpProximo = 5,
        
        .raio = TAM_JOGADOR / 2,
        .velocidade = VELOCIDADE_INICIAL,
        .pontosVida = PV_INICIAL,
        .pontosVidaMaximo = PV_INICIAL,
        .raioColeta = 80.0f,
        .tempoInvulneravel = 0.0f,
    };
}

/**
 * Garante que o personagem fique parado caso haja 
 * interrupção das instruções de movimento. Calcula
 * a normalização para evitar ganho de velocidade
 * ao se movimentar nas diagonais.
 */
void atualizarJogador( Jogador *jogador, float delta ) {
    jogador->direcao = Vector2Zero();
    
    if ( IsKeyDown( KEY_A ) ) jogador->direcao.x -= 1.0f;
    if ( IsKeyDown( KEY_D ) ) jogador->direcao.x += 1.0f;
    if ( IsKeyDown( KEY_W ) ) jogador->direcao.y -= 1.0f;
    if ( IsKeyDown( KEY_S ) ) jogador->direcao.y += 1.0f;

    if ( Vector2LengthSqr( jogador->direcao ) > 0.0f ) {
        jogador->direcao = Vector2Normalize( jogador->direcao );
        jogador->ultimaDirecao = jogador->direcao;
    } else {
        jogador->direcao = Vector2Zero();
    }

    jogador->posicao.x += jogador->direcao.x * jogador->velocidade * delta;
    jogador->posicao.y += jogador->direcao.y * jogador->velocidade * delta;
}

void desenharJogador( Jogador *jogador ) {
    DrawCircleV(
        jogador->posicao,
        jogador->raio,
        BLUE
    );
    desenharPV(jogador);
}

void desenharPV( Jogador *jogador ) {
    DrawRectangleV(
        (Vector2){ 
            jogador->posicao.x - TAM_JOGADOR / 2,
            jogador->posicao.y + TAM_JOGADOR / 2 + ESPACO_VAZIO 
        },
        (Vector2){ 
            TAM_JOGADOR, 
            ESPACO_VAZIO
        },
        RED
    );
    DrawRectangleV(
        (Vector2){ 
            jogador->posicao.x - TAM_JOGADOR / 2,
            jogador->posicao.y + TAM_JOGADOR / 2 + ESPACO_VAZIO 
        },
        (Vector2){ 
            TAM_JOGADOR * jogador->pontosVida / jogador->pontosVidaMaximo,
            ESPACO_VAZIO
        },
        GREEN
    );
}