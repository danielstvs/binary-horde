#include "Inimigo.h"
#include "Util.h"
#include "raymath.h"
#include <math.h>

static const struct {
    float raio, velocidade, pv;
    int valorXP;
    Color cor;
} tabelaInimigos[QTD_TIPOS_INIMIGO] = {
    [INIMIGO_NORMAL] = { 16.0f, 40.0f, 12.0f,  1, ORANGE },
    [INIMIGO_RAPIDO] = { 10.0f, 85.0f,  8.0f,  1, RED    },
    [INIMIGO_TANQUE] = { 32.0f, 20.0f, 60.0f,  4, PURPLE },
    [INIMIGO_CHEFE]  = { 64.0f, 25.0f, 800.0f, 50, MAROON }
};

/**
 *  Multiplicador de dificuldade
 * 
 */
// HP: 1 + 0.15·m + 0.01·m²   (m = minutos)
// Minuto 3 → 1.54×  |  Minuto 10 → 3.5×  |  Minuto 15 → 5.5×
static float calcularEscalaHP( float tempoDecorrido ) {
    float m = tempoDecorrido / 60.0f;
    return 1.0f + 0.15f * m + 0.01f * m * m;
}

// Velocidade: 1 + 0.02·m, teto 1.2×
static float calcularEscalaVelocidade( float tempoDecorrido ) {
    float m = tempoDecorrido / 60.0f;
    float e = 1.0f + 0.02f * m;
    if ( e > 1.2f ) e = 1.2f;
    return e;
}

// XP: 1 + 0.20·m — mantém o ritmo de level up apesar do HP subir
static float calcularEscalaXP( float tempoDecorrido ) {
    float m = tempoDecorrido / 60.0f;
    return 1.0f + 0.20f * m;
}


Inimigo criarInimigo( Vector2 posJogador, int tipoInimigo, int id, float tempoDecorrido ) {
    float escalaHP  = calcularEscalaHP( tempoDecorrido );
    float escalaVel = calcularEscalaVelocidade( tempoDecorrido );
    float escalaXP  = calcularEscalaXP( tempoDecorrido );

    float pvFinal = tabelaInimigos[tipoInimigo].pv * escalaHP;
    int   xpFinal = (int)( tabelaInimigos[tipoInimigo].valorXP * escalaXP + 0.5f );

    return (Inimigo){
        .idInimigo        = id + 1,
        .posicao          = calcularPosicaoCircunferencia( posJogador ),
        .tipo             = tipoInimigo,
        .raio             = tabelaInimigos[tipoInimigo].raio,
        .velocidade       = tabelaInimigos[tipoInimigo].velocidade * escalaVel,
        .pontosVida       = pvFinal,
        .pontosVidaMaximo = pvFinal,
        .valorXP          = xpFinal
    };
}

Inimigo criarChefe( Vector2 posJogador, int id, float tempoDecorrido, int nivel ) {
    float escalaHP  = calcularEscalaHP( tempoDecorrido );
    float escalaVel = calcularEscalaVelocidade( tempoDecorrido );
    float escalaXP  = calcularEscalaXP( tempoDecorrido );

    float fatorNivel = 1.0f + 0.5f * (float)( nivel - 1 );
    if ( fatorNivel < 1.0f ) fatorNivel = 1.0f;

    float pvFinal = 800.0f * escalaHP * fatorNivel;
    int   xpFinal = (int)( 50 * nivel * escalaXP + 0.5f );

    return (Inimigo){
        .idInimigo        = id + 1,
        .posicao          = calcularPosicaoCircunferencia( posJogador ),
        .tipo             = INIMIGO_CHEFE,
        .raio             = 64.0f,
        .velocidade       = 25.0f * escalaVel,
        .pontosVida       = pvFinal,
        .pontosVidaMaximo = pvFinal,
        .valorXP          = xpFinal
    };
}

void atualizarPosInimigo( Inimigo *inimigo, Vector2 posJogador, float delta ) {
    inimigo->posicao = Vector2MoveTowards(
        inimigo->posicao, posJogador, inimigo->velocidade * delta
    );
}

void desenharInimigo( Inimigo *inimigo ) {
    Color cor = tabelaInimigos[inimigo->tipo].cor;

    if ( inimigo->tipo == INIMIGO_CHEFE ) {
        // Aura pulsante
        float puls = 1.0f + 0.06f * sinf( (float)GetTime() * 4.0f );
        DrawCircleV( inimigo->posicao, inimigo->raio * puls,
                     Fade( MAROON, 0.25f ) );
        DrawCircleV( inimigo->posicao, inimigo->raio, MAROON );
        DrawCircleLines( (int)inimigo->posicao.x, (int)inimigo->posicao.y,
                         inimigo->raio + 2, GOLD );

        // Barra de HP grande acima do chefe
        float ratio = inimigo->pontosVida / inimigo->pontosVidaMaximo;
        if ( ratio < 0.0f ) ratio = 0.0f;
        int w = 120;
        DrawRectangle( (int)(inimigo->posicao.x - w/2),
                       (int)(inimigo->posicao.y - inimigo->raio - 18),
                       w, 8, DARKGRAY );
        DrawRectangle( (int)(inimigo->posicao.x - w/2),
                       (int)(inimigo->posicao.y - inimigo->raio - 18),
                       (int)(w * ratio), 8, RED );
        DrawText( "CHEFE", (int)(inimigo->posicao.x - 30),
                  (int)(inimigo->posicao.y - inimigo->raio - 32),
                  14, GOLD );
        return;
    }

    DrawCircleV( inimigo->posicao, inimigo->raio, cor );
    //DrawText( TextFormat("%d", inimigo->idInimigo), (int)inimigo->posicao.x, (int)inimigo->posicao.y, 10, BLACK );

    if ( inimigo->tipo == INIMIGO_TANQUE ) {
        float ratio = inimigo->pontosVida / inimigo->pontosVidaMaximo;
        DrawRectangle( (int)(inimigo->posicao.x - inimigo->raio),
                       (int)(inimigo->posicao.y - inimigo->raio - 8),
                       (int)(inimigo->raio * 2 * ratio), 3, YELLOW );
    }
}