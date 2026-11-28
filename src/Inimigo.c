#include "Inimigo.h"
#include "Util.h"
#include "raymath.h"

static int _proximoIdInimigo = 0;

static const struct {
    float raio,
          velocidade,
          pv;
    int valorXP;
    Color cor;
} tabelaInimigos[QTD_TIPOS_INIMIGO] = {
    [INIMIGO_NORMAL] = { 16.0f, 40.0f, 12.0f, 1, ORANGE },
    [INIMIGO_RAPIDO] = { 10.0f, 85.0f, 8.0f, 1, RED },
    [INIMIGO_TANQUE] = { 32.0f, 20.0f, 60.0f, 4, PURPLE }
};

Inimigo criarInimigo(
    Vector2 posJogador,
    int tipoInimigo,
    int id ) {
        const float escala = 1.0f; // PENSAR DEPOIS
        return (Inimigo){
        .idInimigo = id + 1,
        .posicao = calcularPosicaoCircunferencia( posJogador ),
        .tipo = tipoInimigo,
        .raio = tabelaInimigos[tipoInimigo].raio,
        .velocidade = tabelaInimigos[tipoInimigo].velocidade * escala,
        .pontosVida = tabelaInimigos[tipoInimigo].pv * escala,
        .pontosVidaMaximo = tabelaInimigos[tipoInimigo].pv * escala,
        .valorXP = tabelaInimigos[tipoInimigo].valorXP,
        .ativo = true
    };
}

void atualizarPosInimigo( Inimigo *inimigo, Vector2 posJogador, float delta ) {
    inimigo->posicao = 
        Vector2MoveTowards(
            inimigo->posicao, 
            posJogador, 
            inimigo->velocidade * delta 
        );
}

void desenharInimigo( Inimigo *inimigo ){

    DrawCircleV( 
        inimigo->posicao,
        inimigo->raio,
        tabelaInimigos[inimigo->tipo].cor
    );
    DrawText(
        TextFormat("%d", inimigo->idInimigo),
        inimigo->posicao.x,
        inimigo->posicao.y,
        10,
        BLACK
    );
    // Barra de HP em inimigos tanque
    if ( inimigo->tipo == INIMIGO_TANQUE ) {
        float ratio = inimigo->pontosVida / inimigo->pontosVidaMaximo;
        DrawRectangle( (int)(inimigo->posicao.x - inimigo->raio),
                       (int)(inimigo->posicao.y - inimigo->raio - 8),
                       (int)(inimigo->raio * 2 * ratio), 3, YELLOW );
    }
}