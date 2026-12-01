#include "GradeEspacial.h"
#include <math.h>

static inline int colunaDe( const GradeEspacial *g, float x ) {
    return (int)floorf( ( x - g->origem.x ) / GRADE_TAM_CELULA );
}
static inline int linhaDe( const GradeEspacial *g, float y ) {
    return (int)floorf( ( y - g->origem.y ) / GRADE_TAM_CELULA );
}
static inline int clampInt( int v, int lo, int hi ) {
    return v < lo ? lo : ( v > hi ? hi : v );
}

void reconstruirGrade( GradeEspacial *g,
                       const Inimigo inimigos[], int qtdInimigos,
                       Vector2 centro ) {
    // 1) zera todas as células (custo fixo 32*24 = 768)
    for ( int r = 0; r < GRADE_LINHAS; r++ )
        for ( int c = 0; c < GRADE_COLUNAS; c++ )
            g->celulas[r][c].qtd = 0;

    // 2) origem: canto superior esquerdo do grid em coords de mundo
    g->origem.x = centro.x - ( GRADE_COLUNAS * GRADE_TAM_CELULA ) * 0.5f;
    g->origem.y = centro.y - ( GRADE_LINHAS  * GRADE_TAM_CELULA ) * 0.5f;

    // 3) insere cada inimigo na célula correspondente
    for ( int i = 0; i < qtdInimigos; i++ ) {
        int c = colunaDe( g, inimigos[i].posicao.x );
        int r = linhaDe( g, inimigos[i].posicao.y );
        if ( c < 0 || c >= GRADE_COLUNAS || r < 0 || r >= GRADE_LINHAS ) continue;

        CelulaGrade *cell = &g->celulas[r][c];
        if ( cell->qtd < GRADE_CAP_CELULA )
            cell->indices[cell->qtd++] = i;
        // células cheias: os inimigos excedentes são ignorados neste frame.
    }
}

int consultarGrade( const GradeEspacial *g,
                    Vector2 pos, float raio,
                    int *saida, int maxSaida ) {
    int cMin = clampInt( colunaDe( g, pos.x - raio ), 0, GRADE_COLUNAS - 1 );
    int cMax = clampInt( colunaDe( g, pos.x + raio ), 0, GRADE_COLUNAS - 1 );
    int rMin = clampInt( linhaDe ( g, pos.y - raio ), 0, GRADE_LINHAS  - 1 );
    int rMax = clampInt( linhaDe ( g, pos.y + raio ), 0, GRADE_LINHAS  - 1 );

    int n = 0;
    for ( int r = rMin; r <= rMax; r++ ) {
        for ( int c = cMin; c <= cMax; c++ ) {
            const CelulaGrade *cell = &g->celulas[r][c];
            for ( int k = 0; k < cell->qtd && n < maxSaida; k++ )
                saida[n++] = cell->indices[k];
        }
    }
    return n;
}