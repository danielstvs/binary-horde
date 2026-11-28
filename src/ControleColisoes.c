#include "ControleColisoes.h"
#include "raymath.h"
#include <stddef.h>
#include <math.h>

static bool projetilJaAcertou( const Projetil *p, int idInimigo ) {
    for ( int k = 0; k < p->qtdAcertados; k++ )
        if ( p->inimigosAcertados[k] == idInimigo ) return true;
    return false;
}

static void registrarAcerto( Projetil *p, int idInimigo ) {
    if ( p->qtdAcertados < MAX_INIMIGOS_ACERTADOS )
        p->inimigosAcertados[p->qtdAcertados++] = idInimigo;
}

static bool projetilAcertaInimigo( const Projetil *p, const Inimigo *inimigo ) {
    switch ( p->comportamento ) {
    case FEIXE_INSTANTANEO: {
        Vector2 a = p->posicaoOrigem;
        Vector2 b = { a.x + p->direcao.x * p->comprimentoFeixe,
                      a.y + p->direcao.y * p->comprimentoFeixe };
        Vector2 ab = Vector2Subtract( b, a );
        Vector2 ap = Vector2Subtract( inimigo->posicao, a );
        float abLenSqr = Vector2LengthSqr( ab );
        if ( abLenSqr < 0.001f ) return false;
        float t = Vector2DotProduct( ap, ab ) / abLenSqr;
        if ( t < 0.0f ) t = 0.0f;
        if ( t > 1.0f ) t = 1.0f;
        Vector2 proj = { a.x + ab.x * t, a.y + ab.y * t };
        float r = inimigo->raio + 6.0f;
        return Vector2DistanceSqr( proj, inimigo->posicao ) < r * r;
    }
    default:
        return CheckCollisionCircles( p->posicao, p->raio, inimigo->posicao, inimigo->raio );
    }
}

void verificarColisoesProjeteis( Projetil projeteis[], int qtdProjeteis,
                                  Inimigo inimigos[], int *qtdInimigos,
                                  SistemaProgressao *sp ) {
    // ---- 1. Aplicar dano ----
    for ( int i = 0; i < qtdProjeteis; i++ ) {
        Projetil *p = &projeteis[i];
        if ( !p->ativo || !p->podeCausarDano ) continue;

        for ( int j = 0; j < *qtdInimigos; j++ ) {
            Inimigo *inim = &inimigos[j];
            if ( projetilJaAcertou( p, inim->idInimigo ) ) continue;
            if ( !projetilAcertaInimigo( p, inim ) ) continue;

            inim->pontosVida -= p->dano;
            registrarAcerto( p, inim->idInimigo );

            p->perfuracaoRestante--;
            if ( p->perfuracaoRestante <= 0 ) {
                p->ativo = false;
                break;
            }
        }
    }

    // ---- 2. Swap-and-pop dos inimigos mortos ----
    int j = 0;
    while ( j < *qtdInimigos ) {
        if ( inimigos[j].pontosVida <= 0.0f ) {
            spawnOrbXP( sp, inimigos[j].posicao, inimigos[j].valorXP );
            inimigos[j] = inimigos[*qtdInimigos - 1];   // swap
            ( *qtdInimigos )--;                          // pop
            // NÃO incrementa j — reavalia o novo elemento
        } else {
            j++;
        }
    }
}

void verificarColisaoJogadorInimigos( Jogador *jogador,
                                       Inimigo inimigos[], int qtdInimigos,
                                       float delta ) {
    if ( jogador->tempoInvulneravel > 0.0f ) return;

    for ( int i = 0; i < qtdInimigos; i++ ) {
        if ( CheckCollisionCircles( jogador->posicao, jogador->raio,
                                     inimigos[i].posicao, inimigos[i].raio ) ) {
            float dano = 6.0f + inimigos[i].tipo * 3.0f;
            jogador->pontosVida -= dano;
            jogador->tempoInvulneravel = 0.8f;
            break;
        }
    }
    (void)delta;
}