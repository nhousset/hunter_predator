/*
 * render_sort.h — Tri de Profondeur Z-Order / Y-Sort O(N) au Pixel de Pied (y_feet)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_RENDER_SORT_H
#define HUNTER_RENDER_SORT_H

#include "neogeo_hw.h"

/*
 * Bucket-sort O(N) sur les 224 scanlines visibles + marge basse de 64 lignes
 * pour les grands sprites (palmiers 48x64, Elder Boss 64x64) dont les pieds
 * dépassent le bas de l'écran pendant que la tête/couronne reste visible.
 * Zéro qsort, zéro comparaison : complexité linéaire stricte sur MC68000 @ 12 MHz.
 */
#define YSORT_SCREEN_LINES      224
#define YSORT_BOTTOM_MARGIN     64
#define YSORT_BUCKET_COUNT      (YSORT_SCREEN_LINES + YSORT_BOTTOM_MARGIN)
#define YSORT_MAX_ITEMS         160u

void render_sort_begin(void);
void render_sort_add(u16 asset_id, s16 sx, s16 sy, s16 y_feet_screen, u8 pal_override, u8 hflip);
void render_sort_flush(void);

#endif /* HUNTER_RENDER_SORT_H */
