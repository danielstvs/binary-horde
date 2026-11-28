#include "Armas.h"
#include "raymath.h"
#include <stddef.h>
#include <float.h>
#include <math.h>

// ============================================================================
// TABELA DE DEFINIÇÕES
// ============================================================================
typedef struct DefinicaoArma {
    TipoAtaque comportamento;
    float dano, recarga, velocidade, areaAlcance, duracao;
    int quantidade, perfuracao;
} DefinicaoArma;

static const DefinicaoArma tabelaArmas[QTD_TIPOS_ARMA] = {
    [ARMA_VARINHA]     = { PROJETIL_TELEGUIADO,   8.0f, 1.4f, 340.0f,  6.0f, 4.0f, 1, 1 },
    [ARMA_TREM]        = { PROJETIL_DIRECIONADO, 10.0f, 1.2f, 450.0f,  6.0f, 3.0f, 1, 2 },
    [ARMA_ESPIRITO]    = { PROJETIL_ORBITAL,      7.0f, 6.0f,   4.0f, 75.0f, 3.5f, 2, 999 },
    [ARMA_QUEIMAR]     = { AURA,                  4.0f, 0.5f,   0.0f, 85.0f, 0.5f, 1, 999 },
    [ARMA_ELETRICA]    = { AREA_LANCADA,         18.0f, 3.0f,   0.0f, 55.0f, 0.25f, 1, 999 },
    [ARMA_CHICOTE]     = { GOLPE_INSTANTANEO,    14.0f, 1.6f,   0.0f, 45.0f, 0.18f, 1, 999 },
    [ARMA_BUMERANGUE]  = { PROJETIL_BUMERANGUE,  12.0f, 1.5f, 380.0f, 10.0f, 1.4f, 1, 999 },
    [ARMA_LASER]       = { FEIXE_INSTANTANEO,    15.0f, 1.8f,   0.0f, 600.0f, 0.12f, 1, 999 },
    [ARMA_ESPINHOS]    = { PROJETIL_CIRCULAR,     6.0f, 2.2f, 320.0f,  6.0f, 2.0f, 8, 1 },
    [ARMA_GRANADA]     = { PROJETIL_EXPLOSIVO,   22.0f, 2.8f, 280.0f, 70.0f, 1.2f, 1, 999 },
    [ARMA_ESPADA]      = { GOLPE_CIRCULAR,       16.0f, 1.4f,   0.0f, 60.0f, 0.15f, 1, 999 },
    [ARMA_METRALHADORA]= { PROJETIL_DIRECIONADO,  5.0f, 1.0f, 520.0f,  5.0f, 1.2f, 5, 1 }
};

// ============================================================================
// ARSENAL
// ============================================================================
Arma criarArma( IdentificadorArma id ) {
    const DefinicaoArma *def = &tabelaArmas[id];
    return (Arma){
        .id = id, .comportamento = def->comportamento,
        .nivel = 1,
        .recargaBase = def->recarga, .recargaRestante = 0.0f,
        .dano = def->dano, .velocidade = def->velocidade,
        .areaAlcance = def->areaAlcance, .duracao = def->duracao,
        .qtdProjeteis = def->quantidade, .perfuracao = def->perfuracao,
        .ativa = true
    };
}

bool equiparArma( Arma arsenal[], int *qtdArmasAtivas, IdentificadorArma id ) {
    for ( int i = 0; i < QTD_MAX_ARMAS_JOGADOR; i++ ) {
        if ( arsenal[i].ativa && arsenal[i].id == id ) {
            evoluirArma( &arsenal[i] );
            return true;
        }
    }
    for ( int i = 0; i < QTD_MAX_ARMAS_JOGADOR; i++ ) {
        if ( !arsenal[i].ativa ) {
            arsenal[i] = criarArma( id );
            if ( qtdArmasAtivas ) ( *qtdArmasAtivas )++;
            return true;
        }
    }
    return false;
}

void evoluirArma( Arma *arma ) {
    arma->nivel++;
    arma->dano *= 1.15f;
    arma->velocidade *= 1.08f;
    arma->areaAlcance *= 1.10f;
    arma->duracao *= 1.08f;
    arma->recargaBase *= 0.92f;
    if ( arma->recargaBase < 0.15f ) arma->recargaBase = 0.15f;
    if ( arma->nivel % 2 == 0 ) arma->qtdProjeteis++;
}

// ============================================================================
// HELPERS
// ============================================================================

// Append: pega a próxima posição livre e incrementa o contador.
static Projetil *obterSlotLivre( Projetil projeteis[], int *qtdProjeteis ) {
    if ( *qtdProjeteis >= QTD_MAX_PROJETEIS ) return NULL;
    Projetil *p = &projeteis[*qtdProjeteis];
    ( *qtdProjeteis )++;
    *p = (Projetil){ 0 };
    return p;
}

// Retorna os 'qtd' inimigos mais próximos, ordenados por distância.
static int encontrarInimigosMaisProximos(
    Vector2 origem, const Inimigo inimigos[], int qtdAtivos,
    int *outIndices, int qtd
) {
    for ( int i = 0; i < qtd; i++ ) outIndices[i] = -1;
    int encontrados = 0;

    for ( int i = 0; i < qtdAtivos; i++ ) {
        float d = Vector2DistanceSqr( origem, inimigos[i].posicao );
        int pos = -1;
        for ( int k = 0; k < qtd; k++ ) {
            if ( outIndices[k] < 0 ) { pos = k; break; }
            float dk = Vector2DistanceSqr( origem, inimigos[outIndices[k]].posicao );
            if ( d < dk ) { pos = k; break; }
        }
        if ( pos < 0 ) continue;
        for ( int k = qtd - 1; k > pos; k-- ) outIndices[k] = outIndices[k - 1];
        outIndices[pos] = i;
        if ( encontrados < qtd ) encontrados++;
    }
    return encontrados;
}

// Alvo mais alinhado com a direção, dentro de alcance e cone.
static int encontrarInimigoNoCone(
    Vector2 origem, Vector2 direcao,
    const Inimigo inimigos[], int qtdAtivos,
    float alcance, float anguloMaximoRad
) {
    int melhor = -1;
    float menorAngulo = anguloMaximoRad;
    float alcanceSqr = alcance * alcance;

    for ( int i = 0; i < qtdAtivos; i++ ) {
        Vector2 para = Vector2Subtract( inimigos[i].posicao, origem );
        float distSqr = Vector2LengthSqr( para );
        if ( distSqr > alcanceSqr || distSqr < 0.001f ) continue;

        Vector2 dirInimigo = Vector2Normalize( para );
        float cosAng = Vector2DotProduct( direcao, dirInimigo );
        if ( cosAng <= 0.0f ) continue;
        if ( cosAng > 1.0f ) cosAng = 1.0f;

        float ang = acosf( cosAng );
        if ( ang < menorAngulo ) {
            menorAngulo = ang;
            melhor = i;
        }
    }
    return melhor;
}

// ============================================================================
// DISPARO
// ============================================================================
static bool dispararArma(
    const Arma *arma, Vector2 posJogador, Vector2 direcaoJogador,
    Projetil projeteis[], int *qtdProjeteis,
    const Inimigo inimigos[], int qtdInimigosAtivos
) {
    switch ( arma->comportamento ) {

    case PROJETIL_TELEGUIADO: {
        int indices[MAX_ALVOS_TELEGUIADO];
        int qtdDesejada = arma->qtdProjeteis;
        if ( qtdDesejada > MAX_ALVOS_TELEGUIADO ) qtdDesejada = MAX_ALVOS_TELEGUIADO;

        int encontrados = encontrarInimigosMaisProximos(
            posJogador, inimigos, qtdInimigosAtivos, indices, qtdDesejada
        );
        if ( encontrados <= 0 ) return false;

        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;

            int idxAlvo = indices[i % encontrados];
            Vector2 para = Vector2Subtract( inimigos[idxAlvo].posicao, posJogador );
            Vector2 dir = ( Vector2LengthSqr( para ) > 0.001f )
                        ? Vector2Normalize( para ) : (Vector2){ 1.0f, 0.0f };

            // Se há menos alvos que projéteis, abre leque para não sobrepor
            if ( arma->qtdProjeteis > encontrados && encontrados > 0 ) {
                int voltas = ( arma->qtdProjeteis + encontrados - 1 ) / encontrados;
                int voltaAtual = i / encontrados;
                if ( voltas > 1 ) {
                    float leque = ( voltaAtual - ( voltas - 1 ) * 0.5f ) * 0.10f;
                    dir = Vector2Rotate( dir, leque );
                }
            }

            *p = (Projetil){
                .ativo = true, .comportamento = PROJETIL_TELEGUIADO,
                .posicao = posJogador, .direcao = dir,
                .dano = arma->dano, .velocidade = arma->velocidade,
                .raio = arma->areaAlcance, .tempoVidaRestante = arma->duracao,
                .perfuracaoRestante = arma->perfuracao,
                .podeCausarDano = true, .cor = SKYBLUE
            };
        }
        return true;
    }

    case PROJETIL_DIRECIONADO: {
        // Mira assistida em cone
        Vector2 dirFinal = direcaoJogador;
        float cone = ( arma->id == ARMA_METRALHADORA ) ? 0.60f : 0.45f;
        int alvo = encontrarInimigoNoCone(
            posJogador, direcaoJogador, inimigos, qtdInimigosAtivos, 550.0f, cone
        );
        if ( alvo >= 0 ) {
            Vector2 para = Vector2Subtract( inimigos[alvo].posicao, posJogador );
            if ( Vector2LengthSqr( para ) > 0.001f ) dirFinal = Vector2Normalize( para );
        }

        float spread = ( arma->id == ARMA_METRALHADORA ) ? 0.06f : 0.10f;
        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;

            float leque = ( i - ( arma->qtdProjeteis - 1 ) * 0.5f ) * spread;
            *p = (Projetil){
                .ativo = true, .comportamento = PROJETIL_DIRECIONADO,
                .posicao = posJogador, .direcao = Vector2Rotate( dirFinal, leque ),
                .dano = arma->dano, .velocidade = arma->velocidade,
                .raio = arma->areaAlcance, .tempoVidaRestante = arma->duracao,
                .perfuracaoRestante = arma->perfuracao,
                .podeCausarDano = true,
                .cor = ( arma->id == ARMA_METRALHADORA ) ? GRAY : DARKGRAY
            };
        }
        return true;
    }

    case PROJETIL_ORBITAL: {
        float passo = ( 2.0f * PI ) / (float)arma->qtdProjeteis;
        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;
            float angulo = passo * i;
            *p = (Projetil){
                .ativo = true, .comportamento = PROJETIL_ORBITAL,
                .posicao = { posJogador.x + cosf( angulo ) * arma->areaAlcance,
                             posJogador.y + sinf( angulo ) * arma->areaAlcance },
                .dano = arma->dano, .velocidade = arma->velocidade,
                .raio = 10.0f, .raioOrbita = arma->areaAlcance,
                .anguloOrbita = angulo, .tempoVidaRestante = arma->duracao,
                .perfuracaoRestante = arma->perfuracao,
                .podeCausarDano = true, .cor = PURPLE
            };
        }
        return true;
    }

    case AURA: {
        Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
        if ( !p ) return false;
        *p = (Projetil){
            .ativo = true, .comportamento = AURA,
            .posicao = posJogador, .dano = arma->dano,
            .raio = arma->areaAlcance, .tempoVidaRestante = arma->duracao,
            .perfuracaoRestante = arma->perfuracao,
            .podeCausarDano = true, .cor = ORANGE
        };
        return true;
    }

    case GOLPE_INSTANTANEO: {
        float lado = ( direcaoJogador.x >= 0.0f ) ? 1.0f : -1.0f;
        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;
            float dirGolpe = ( i % 2 == 0 ) ? lado : -lado;
            float alturaY = -( i / 2 ) * 24.0f;
            Vector2 offset = { dirGolpe * ( arma->areaAlcance + 20.0f ), alturaY };
            *p = (Projetil){
                .ativo = true, .comportamento = GOLPE_INSTANTANEO,
                .posicao = Vector2Add( posJogador, offset ), .offsetJogador = offset,
                .dano = arma->dano, .raio = arma->areaAlcance,
                .tempoVidaRestante = arma->duracao, .perfuracaoRestante = arma->perfuracao,
                .podeCausarDano = true, .cor = MAROON
            };
        }
        return true;
    }

    case AREA_LANCADA: {
        if ( qtdInimigosAtivos <= 0 ) return false;
        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            int alvoIdx = GetRandomValue( 0, qtdInimigosAtivos - 1 );
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;
            *p = (Projetil){
                .ativo = true, .comportamento = AREA_LANCADA,
                .posicao = inimigos[alvoIdx].posicao, .dano = arma->dano,
                .raio = arma->areaAlcance, .atrasoAtivacao = 0.35f,
                .tempoVidaRestante = arma->duracao, .perfuracaoRestante = arma->perfuracao,
                .podeCausarDano = false, .cor = GOLD
            };
        }
        return true;
    }

    case PROJETIL_BUMERANGUE: {
        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;
            float leque = ( i - ( arma->qtdProjeteis - 1 ) * 0.5f ) * 0.20f;
            *p = (Projetil){
                .ativo = true, .comportamento = PROJETIL_BUMERANGUE,
                .posicao = posJogador, .posicaoOrigem = posJogador,
                .direcao = Vector2Rotate( direcaoJogador, leque ),
                .dano = arma->dano, .velocidade = arma->velocidade,
                .raio = arma->areaAlcance,
                .tempoVidaRestante = arma->duracao, .tempoVidaTotal = arma->duracao,
                .perfuracaoRestante = arma->perfuracao,
                .indoVoltando = false, .podeCausarDano = true, .cor = LIME
            };
        }
        return true;
    }

    case FEIXE_INSTANTANEO: {
        Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
        if ( !p ) return false;
        *p = (Projetil){
            .ativo = true, .comportamento = FEIXE_INSTANTANEO,
            .posicao = posJogador, .posicaoOrigem = posJogador,
            .direcao = direcaoJogador, .dano = arma->dano,
            .raio = 6.0f, .tempoVidaRestante = arma->duracao,
            .comprimentoFeixe = arma->areaAlcance,
            .perfuracaoRestante = arma->perfuracao,
            .podeCausarDano = true, .cor = RED
        };
        return true;
    }

    case PROJETIL_CIRCULAR: {
        float passo = ( 2.0f * PI ) / (float)arma->qtdProjeteis;
        for ( int i = 0; i < arma->qtdProjeteis; i++ ) {
            Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
            if ( !p ) break;
            float ang = passo * i;
            *p = (Projetil){
                .ativo = true, .comportamento = PROJETIL_CIRCULAR,
                .posicao = posJogador,
                .direcao = { cosf( ang ), sinf( ang ) },
                .dano = arma->dano, .velocidade = arma->velocidade,
                .raio = arma->areaAlcance, .tempoVidaRestante = arma->duracao,
                .perfuracaoRestante = arma->perfuracao,
                .podeCausarDano = true, .cor = PINK
            };
        }
        return true;
    }

    case PROJETIL_EXPLOSIVO: {
        int alvoIdx = -1;
        float menorDist = FLT_MAX;
        for ( int i = 0; i < qtdInimigosAtivos; i++ ) {
            float d = Vector2DistanceSqr( posJogador, inimigos[i].posicao );
            if ( d < menorDist ) { menorDist = d; alvoIdx = i; }
        }
        if ( alvoIdx < 0 ) return false;

        Vector2 dir = Vector2Normalize( Vector2Subtract( inimigos[alvoIdx].posicao, posJogador ) );
        Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
        if ( !p ) return false;
        *p = (Projetil){
            .ativo = true, .comportamento = PROJETIL_EXPLOSIVO,
            .posicao = posJogador, .direcao = dir,
            .dano = arma->dano, .velocidade = arma->velocidade,
            .raio = 10.0f, .raioExplosao = arma->areaAlcance,
            .tempoVidaRestante = arma->duracao, .tempoVidaTotal = arma->duracao,
            .perfuracaoRestante = arma->perfuracao,
            .podeCausarDano = false, .cor = DARKGREEN
        };
        return true;
    }

    case GOLPE_CIRCULAR: {
        Projetil *p = obterSlotLivre( projeteis, qtdProjeteis );
        if ( !p ) return false;
        *p = (Projetil){
            .ativo = true, .comportamento = GOLPE_CIRCULAR,
            .posicao = posJogador, .dano = arma->dano,
            .raio = arma->areaAlcance, .tempoVidaRestante = arma->duracao,
            .perfuracaoRestante = arma->perfuracao,
            .podeCausarDano = true, .cor = (Color){ 200, 220, 255, 255 }
        };
        return true;
    }

    default: return false;
    }
}

// ============================================================================
// ATUALIZAÇÃO
// ============================================================================
void atualizarArmas( Arma arsenal[],
                     Vector2 posJogador, Vector2 direcaoJogador,
                     Projetil projeteis[], int *qtdProjeteis,
                     const Inimigo inimigos[], int qtdInimigosAtivos,
                     float delta ) {
    for ( int i = 0; i < QTD_MAX_ARMAS_JOGADOR; i++ ) {
        Arma *arma = &arsenal[i];
        if ( !arma->ativa ) continue;

        arma->recargaRestante -= delta;
        while ( arma->recargaRestante <= 0.0f ) {
            if ( dispararArma( arma, posJogador, direcaoJogador,
                               projeteis, qtdProjeteis, inimigos, qtdInimigosAtivos ) ) {
                arma->recargaRestante += arma->recargaBase;
            } else {
                arma->recargaRestante = 0.0f;
                break;
            }
        }
    }
}

void atualizarProjeteis( Projetil projeteis[], int *qtdProjeteis,
                         Vector2 posJogador, float delta ) {
    for ( int i = 0; i < *qtdProjeteis; i++ ) {
        Projetil *p = &projeteis[i];
        if ( !p->ativo ) continue;

        p->tempoVidaRestante -= delta;

        switch ( p->comportamento ) {
        case PROJETIL_TELEGUIADO:
        case PROJETIL_DIRECIONADO:
        case PROJETIL_CIRCULAR:
            p->posicao.x += p->direcao.x * p->velocidade * delta;
            p->posicao.y += p->direcao.y * p->velocidade * delta;
            if ( Vector2DistanceSqr( posJogador, p->posicao ) > 2000000.0f )
                p->ativo = false;
            break;

        case PROJETIL_BUMERANGUE: {
            float decorrido = p->tempoVidaTotal - p->tempoVidaRestante;
            if ( !p->indoVoltando && decorrido >= p->tempoVidaTotal * 0.5f ) {
                p->indoVoltando = true;
                p->qtdAcertados = 0;  // pode acertar de novo na volta
            }
            if ( p->indoVoltando ) {
                Vector2 dir = Vector2Subtract( posJogador, p->posicao );
                if ( Vector2LengthSqr( dir ) > 1.0f )
                    p->direcao = Vector2Normalize( dir );
                p->posicao.x += p->direcao.x * p->velocidade * delta;
                p->posicao.y += p->direcao.y * p->velocidade * delta;
                if ( Vector2DistanceSqr( posJogador, p->posicao ) < 900.0f )
                    p->ativo = false;
            } else {
                p->posicao.x += p->direcao.x * p->velocidade * delta;
                p->posicao.y += p->direcao.y * p->velocidade * delta;
            }
            break;
        }

        case PROJETIL_ORBITAL:
            p->anguloOrbita += p->velocidade * delta;
            p->posicao.x = posJogador.x + cosf( p->anguloOrbita ) * p->raioOrbita;
            p->posicao.y = posJogador.y + sinf( p->anguloOrbita ) * p->raioOrbita;
            break;

        case AURA:
            p->posicao = posJogador;
            break;

        case GOLPE_INSTANTANEO:
            p->posicao = Vector2Add( posJogador, p->offsetJogador );
            break;

        case GOLPE_CIRCULAR:
            p->posicao = posJogador;
            break;

        case AREA_LANCADA:
            if ( p->atrasoAtivacao > 0.0f ) {
                p->atrasoAtivacao -= delta;
                p->podeCausarDano = false;
                p->tempoVidaRestante += delta;  // não consome duração antes do impacto
            } else {
                p->podeCausarDano = true;
            }
            break;

        case FEIXE_INSTANTANEO:
            // Dano é checado em verificarColisoesProjeteis por interseção de linha
            break;

        case PROJETIL_EXPLOSIVO:
            p->posicao.x += p->direcao.x * p->velocidade * delta;
            p->posicao.y += p->direcao.y * p->velocidade * delta;
            if ( p->tempoVidaRestante <= 0.0f && p->tempoVidaTotal > 0.0f ) {
                // Detona → vira explosão em área
                p->comportamento = AREA_LANCADA;
                p->raio = p->raioExplosao;
                p->tempoVidaRestante = 0.25f;
                p->tempoVidaTotal = 0.0f;
                p->atrasoAtivacao = 0.0f;
                p->podeCausarDano = true;
                p->qtdAcertados = 0;
                p->cor = ORANGE;
            }
            break;
        }

        if ( p->tempoVidaRestante <= 0.0f && p->comportamento != PROJETIL_EXPLOSIVO ) {
            p->ativo = false;
        }
    }
}

void compactarProjeteis( Projetil projeteis[], int *qtdProjeteis ) {
    int i = 0;
    while ( i < *qtdProjeteis ) {
        if ( !projeteis[i].ativo ) {
            projeteis[i] = projeteis[*qtdProjeteis - 1];
            ( *qtdProjeteis )--;
        } else {
            i++;
        }
    }
}

void desenharProjeteis( const Projetil projeteis[], int qtdProjeteis ) {
    for ( int i = 0; i < qtdProjeteis; i++ ) {
        const Projetil *p = &projeteis[i];
        if ( !p->ativo ) continue;

        if ( p->comportamento == AURA ) {
            DrawCircleV( p->posicao, p->raio, Fade( p->cor, 0.22f ) );
            DrawCircleLines( (int)p->posicao.x, (int)p->posicao.y, p->raio, p->cor );
        } else if ( p->comportamento == AREA_LANCADA ) {
            if ( p->atrasoAtivacao > 0.0f )
                DrawCircleLines( (int)p->posicao.x, (int)p->posicao.y, p->raio, p->cor );
            else
                DrawCircleV( p->posicao, p->raio, Fade( p->cor, 0.5f ) );
        } else if ( p->comportamento == FEIXE_INSTANTANEO ) {
            Vector2 fim = {
                p->posicaoOrigem.x + p->direcao.x * p->comprimentoFeixe,
                p->posicaoOrigem.y + p->direcao.y * p->comprimentoFeixe
            };
            DrawLineEx( p->posicaoOrigem, fim, 4.0f, p->cor );
        } else if ( p->comportamento == GOLPE_CIRCULAR ) {
            DrawCircleV( p->posicao, p->raio, Fade( p->cor, 0.5f ) );
            DrawCircleLines( (int)p->posicao.x, (int)p->posicao.y, p->raio, p->cor );
        } else {
            DrawCircleV( p->posicao, p->raio, Fade( p->cor, 0.85f ) );
        }
    }
}