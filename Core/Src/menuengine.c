// menu_engine.c
#include "menuengine.h"
#include <stddef.h>


#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <string.h>
#include <stdio.h>

#define OLED_VISIBLE_LINES 5   // 5 lignes de 12 px de haut sur un écran 128x64
#define LINE_HEIGHT        12


void Menu_Init(MenuContext *ctx, const MenuItem *root, uint8_t count) {
    ctx->current_menu = root;
    ctx->item_count = count;
    ctx->selected_index = 0;
    ctx->parent_menu = NULL;
    ctx->parent_count = 0;
}

void Menu_Move(MenuContext *ctx, int8_t delta) {
    if (ctx->item_count == 0) return;
    int16_t next = (int16_t)ctx->selected_index + delta;
    if (next < 0) next = ctx->item_count - 1;          // Boucle en haut -> bas
    else if (next >= ctx->item_count) next = 0;        // Boucle en bas -> haut
    ctx->selected_index = (uint8_t)next;
}

void Menu_BackAction(void) { } // Fonction repère pour l'entrée "Retour"

void Menu_Select(MenuContext *ctx) {
    const MenuItem *item = &ctx->current_menu[ctx->selected_index];

    if (item->submenu != NULL && item->submenu_count > 0) {
        // Entrer dans le sous-menu
        ctx->parent_menu = ctx->current_menu;
        ctx->parent_count = ctx->item_count;
        ctx->current_menu = item->submenu;
        ctx->item_count = item->submenu_count;
        ctx->selected_index = 0;
    }
    else if (item->callback == Menu_BackAction) {
        // Remonter au menu parent !
        if (ctx->parent_menu != NULL) {
            ctx->current_menu = ctx->parent_menu;
            ctx->item_count = ctx->parent_count;
            ctx->selected_index = 0;
            ctx->parent_menu = NULL;
        }
    }
    else if (item->callback != NULL) {
        item->callback();
    }
}


void Menu_RenderOLED(const MenuContext *ctx)
{
    const MenuItem *list = ctx->current_menu;
    uint8_t count = ctx->item_count;
    uint8_t sel = ctx->selected_index;

    /* Calcul du défilement (scroll) si le menu a plus de 5 lignes */
    uint8_t start = 0;
    if (sel >= OLED_VISIBLE_LINES) {
        start = sel - OLED_VISIBLE_LINES + 1;
    }

    ssd1306_Fill(Black);

    for (uint8_t i = 0; i < OLED_VISIBLE_LINES && (start + i) < count; i++) {
        uint8_t idx = start + i;
        uint8_t y = i * LINE_HEIGHT + 2;

        /* 1. Curseur '>' devant la ligne sélectionnée */
        ssd1306_SetCursor(0, y);
        if (idx == sel) {
            ssd1306_WriteString(">", Font_7x10, White);
        } else {
            ssd1306_WriteString(" ", Font_7x10, White);
        }

        /* 2. Texte de l'entrée du menu */
        ssd1306_SetCursor(12, y);
        ssd1306_WriteString((char *)list[idx].label, Font_7x10, White);
        ssd1306_UpdateScreen();
    }
}
