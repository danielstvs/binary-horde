#include "Progressao.h"
#include "raymath.h"
#include <string.h>
#include <math.h>

void inicializarProgressao( SistemaProgressao *sp ) {
    memset( sp, 0, sizeof( *sp ) );
}

void spawnOrbXP( SistemaProgressao *sp, Vector2 posicao, int valor ) {
    if ( sp->qtdOrbsAtivos >= QTD_MAX_ORBS_XP ) return;
    sp->orbs[sp->qtdOrbsAtivos++] = (OrbXP){
        .posicao = posicao, .valor = valor,
        .tempo = (float)GetRandomValue( 0, 628 ) / 100.0f
    };
}

void atualizarOrbsXP( SistemaProgressao *sp, Jogador *jogador, float delta ) {
    int i = 0;
    while ( i < sp->qtdOrbsAtivos ) {
        OrbXP *o = &sp->orbs[i];
        o->tempo += delta;

        float d = Vector2DistanceSqr( o->posicao, jogador->posicao );
        float raioColetaSqr = jogador->raioColeta * jogador->raioColeta;

        if ( d < raioColetaSqr ) {
            Vector2 dir = Vector2Subtract( jogador->posicao, o->posicao );
            float len = Vector2Length( dir );
            if ( len > 1.0f ) {
                dir = Vector2Scale( dir, 1.0f / len );
                o->posicao.x += dir.x * 450.0f * delta;
                o->posicao.y += dir.y * 450.0f * delta;
            }
            // Recalcula após atração para não perder coleta no mesmo frame
            d = Vector2DistanceSqr( o->posicao, jogador->posicao );
        }

        if ( d < 20.0f * 20.0f ) {
            jogador->xp += o->valor;
            sp->orbs[i] = sp->orbs[sp->qtdOrbsAtivos - 1];  // swap
            sp->qtdOrbsAtivos--;                              // pop
            // não incrementa i
        } else {
            i++;
        }
    }
}

void desenharOrbsXP( const SistemaProgressao *sp ) {
    for ( int i = 0; i < sp->qtdOrbsAtivos; i++ ) {
        const OrbXP *o = &sp->orbs[i];
        float bob = sinf( o->tempo * 6.0f ) * 2.0f;
        Color cor = ( o->valor >= 4 ) ? (Color){ 255, 100, 255, 255 }
                                       : (Color){ 100, 200, 255, 255 };
        DrawCircle( (int)o->posicao.x, (int)(o->posicao.y + bob), 5, cor );
    }
}

// ---------- MENU DE LEVEL UP ----------
const char *nomeUpgrade( TipoUpgrade t ) {
    switch ( t ) {
        case UP_DANO:       return "Dano +15%";
        case UP_CADENCIA:   return "Cadencia +12%";
        case UP_VELOCIDADE: return "Velocidade +10%";
        case UP_PV_MAX:     return "PV Maximo +20";
        case UP_COLETA:     return "Raio de coleta +25%";
        case UP_NOVA_ARMA:  return "Nova arma / Evolucao";
        default:            return "?";
    }
}

const char *descUpgrade( TipoUpgrade t ) {
    switch ( t ) {
        case UP_DANO:       return "Todas as armas ficam mais fortes";
        case UP_CADENCIA:   return "Armas recarregam mais rapido";
        case UP_VELOCIDADE: return "Movimentacao mais agil";
        case UP_PV_MAX:     return "Aumenta HP e cura 20";
        case UP_COLETA:     return "Atrai orbs de mais longe";
        case UP_NOVA_ARMA:  return "Adiciona ou evolui uma arma aleatoria";
        default:            return "?";
    }
}

void sortearUpgrades( SistemaProgressao *sp, const Jogador *jogador ) {
    (void)jogador;
    bool usados[QTD_TIPOS_UPGRADE] = { false };
    for ( int i = 0; i < QTD_OPCOES_UPGRADE; i++ ) {
        int r;
        do { r = GetRandomValue( 0, QTD_TIPOS_UPGRADE - 1 ); } while ( usados[r] );
        usados[r] = true;
        sp->opcoes[i] = (TipoUpgrade)r;
    }
    sp->armaSorteada = (IdentificadorArma)GetRandomValue( 0, QTD_TIPOS_ARMA - 1 );
}

void aplicarUpgrade( TipoUpgrade tipo, Jogador *jogador, IdentificadorArma armaSorteada ) {
    switch ( tipo ) {
    case UP_DANO:
        for ( int i = 0; i < QTD_MAX_ARMAS_JOGADOR; i++ )
            if ( jogador->armas[i].ativa ) jogador->armas[i].dano *= 1.15f;
        break;
    case UP_CADENCIA:
        for ( int i = 0; i < QTD_MAX_ARMAS_JOGADOR; i++ )
            if ( jogador->armas[i].ativa ) {
                jogador->armas[i].recargaBase *= 0.88f;
                if ( jogador->armas[i].recargaBase < 0.15f )
                    jogador->armas[i].recargaBase = 0.15f;
            }
        break;
    case UP_VELOCIDADE:
        jogador->velocidade *= 1.10f;
        break;
    case UP_PV_MAX:
        jogador->pontosVidaMaximo += 20.0f;
        jogador->pontosVida += 20.0f;
        if ( jogador->pontosVida > jogador->pontosVidaMaximo )
            jogador->pontosVida = jogador->pontosVidaMaximo;
        break;
    case UP_COLETA:
        jogador->raioColeta *= 1.25f;
        break;
    case UP_NOVA_ARMA:
        if ( !equiparArma( jogador->armas, &jogador->qtdArmasAtivas, armaSorteada ) ) {
            // Fallback: arsenal cheio e arma não equipada → dano geral
            for ( int i = 0; i < QTD_MAX_ARMAS_JOGADOR; i++ )
                if ( jogador->armas[i].ativa ) jogador->armas[i].dano *= 1.15f;
        }
        break;
    default: break;
    }
}

void desenharMenuLevelUp( const SistemaProgressao *sp ) {
    DrawRectangle( 0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 0, 0, 0, 190 } );
    DrawText( "LEVEL UP!", GetScreenWidth()/2 - 120, 80, 56, YELLOW );
    DrawText( "Escolha 1 / 2 / 3", GetScreenWidth()/2 - 120, 150, 24, LIGHTGRAY );

    for ( int i = 0; i < QTD_OPCOES_UPGRADE; i++ ) {
        int w = 300, h = 180;
        int x = 60 + i * ( w + 30 );
        int y = 240;
        Rectangle r = { (float)x, (float)y, (float)w, (float)h };
        DrawRectangleRounded( r, 0.15f, 8, (Color){ 45, 45, 65, 255 } );
        DrawRectangleRoundedLines( r, 0.15f, 8, (Color){ 100, 200, 255, 255 } );
        DrawText( TextFormat( "[%d]", i + 1 ), x + 15, y + 15, 30, YELLOW );
        DrawText( nomeUpgrade( sp->opcoes[i] ), x + 15, y + 65, 24, WHITE );
        DrawText( descUpgrade( sp->opcoes[i] ), x + 15, y + 115, 18, LIGHTGRAY );
    }
}