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
    if ( p->comportamento == FEIXE_INSTANTANEO ) {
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
    return CheckCollisionCircles( p->posicao, p->raio,
                                   inimigo->posicao, inimigo->raio );
}

void verificarColisoesProjeteis(
    Projetil projeteis[], int qtdProjeteis,
    Inimigo inimigos[], int *qtdInimigos,
    SistemaProgressao *sp,
    const GradeEspacial *grade ) {

    int candidatos[GRADE_MAX_RESULTADOS];

    // Aplicar dano (usa grade; NÃO remove ainda)
    for ( int i = 0; i < qtdProjeteis; i++ ) {
        Projetil *p = &projeteis[i];
        if ( !p->ativo || !p->podeCausarDano ) continue;

        // Alcance de consulta: cobre o projétil + o maior inimigo possível
        float raioConsulta;
        Vector2 centro;

        if ( p->comportamento == FEIXE_INSTANTANEO ) {
            // Consulta uma caixa em torno da linha
            Vector2 meio = {
                p->posicaoOrigem.x + p->direcao.x * p->comprimentoFeixe * 0.5f,
                p->posicaoOrigem.y + p->direcao.y * p->comprimentoFeixe * 0.5f
            };
            centro = meio;
            raioConsulta = p->comprimentoFeixe * 0.5f + 64.0f;
        } else {
            centro = p->posicao;
            raioConsulta = p->raio + 64.0f;
        }

        int n = consultarGrade( grade, centro, raioConsulta,
                                candidatos, GRADE_MAX_RESULTADOS );

        for ( int k = 0; k < n; k++ ) {
            int j = candidatos[k];
            if ( j < 0 || j >= *qtdInimigos ) continue;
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

    // Swap-and-pop dos mortos (invalida a grade; por isso é o último passo)
    int j = 0;
    while ( j < *qtdInimigos ) {
        if ( inimigos[j].pontosVida <= 0.0f ) {
            spawnOrbXP( sp, inimigos[j].posicao, inimigos[j].valorXP );
            inimigos[j] = inimigos[*qtdInimigos - 1];
            ( *qtdInimigos )--;
        } else {
            j++;
        }
    }
}

void verificarColisaoJogadorInimigos(
    Jogador *jogador,
    Inimigo inimigos[], int qtdInimigos,
    const GradeEspacial *grade ) {

    if ( jogador->tempoInvulneravel > 0.0f ) return;

    int candidatos[GRADE_MAX_RESULTADOS];
    float raioConsulta = jogador->raio + 64.0f;
    int n = consultarGrade( grade, jogador->posicao, raioConsulta,
                            candidatos, GRADE_MAX_RESULTADOS );

    for ( int k = 0; k < n; k++ ) {
        int j = candidatos[k];
        if ( j < 0 || j >= qtdInimigos ) continue;

        if ( CheckCollisionCircles( jogador->posicao, jogador->raio,
                                     inimigos[j].posicao, inimigos[j].raio ) ) {
            float dano = 6.0f + inimigos[j].tipo * 3.0f;
            if ( inimigos[j].tipo == INIMIGO_CHEFE ) dano *= 3.0f;
            jogador->pontosVida -= dano;
            jogador->tempoInvulneravel = 0.8f;
            break;
        }
    }
}