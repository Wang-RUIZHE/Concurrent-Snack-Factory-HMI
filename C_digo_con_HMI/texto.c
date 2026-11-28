#include "texto.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <stdint.h>

static FT_Library biblioteca;
static FT_Face fuente;

int iniciarTexto(void)
{
    if (FT_Init_FreeType(&biblioteca))
        return -1;

    if (FT_New_Face(biblioteca,
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        0, &fuente)) {
        FT_Done_FreeType(biblioteca);
        return -1;
    }

    return 0;
}

void cerrarTexto(void)
{
    FT_Done_Face(fuente);
    FT_Done_FreeType(biblioteca);
}

void texto(SDL_Renderer *r, const char *cadena,
           int x, int y, int size, SDL_Color color)
{
    FT_Set_Pixel_Sizes(fuente, 0, size);

    const unsigned char *p =
        (const unsigned char *)cadena;

    while (*p) {

        unsigned long c = *p++;

        // Decodificacion UTF-8
        if ((c & 0xE0) == 0xC0 && *p) {
            c = ((c & 0x1F) << 6) | (*p++ & 0x3F);
        }

        if (FT_Load_Char(fuente, c, FT_LOAD_RENDER))
            continue;

        FT_GlyphSlot g = fuente->glyph;
        FT_Bitmap *b = &g->bitmap;

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        for (unsigned int fila = 0; fila < b->rows; fila++) {
            for (unsigned int col = 0; col < b->width; col++) {

                unsigned char alpha =
                    b->buffer[fila * b->pitch + col];

                if (alpha == 0)
                    continue;

                SDL_SetRenderDrawColor(
                    r, color.r, color.g, color.b, alpha);

                SDL_RenderDrawPoint(
                    r,
                    x + g->bitmap_left + col,
                    y + size - g->bitmap_top + fila
                );
            }
        }

        x += g->advance.x >> 6;
    }
}
