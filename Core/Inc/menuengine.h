// menu_engine.h
#ifndef MENU_ENGINE_H
#define MENU_ENGINE_H

#include <stdint.h>

typedef struct MenuItem MenuItem;

struct MenuItem {
    const char *label;            // Texte affiché (ex: "Mode SUMP")
    const MenuItem *submenu;      // Pointeur vers un sous-menu (NULL si action simple)
    uint8_t submenu_count;        // Nombre d'entrées dans le sous-menu
    void (*callback)(void);       // Fonction appelée lors du clic (NULL si sous-menu)
};

typedef struct {
    const MenuItem *current_menu;
    uint8_t item_count;
    uint8_t selected_index;
    const MenuItem *parent_menu;  // Pour gérer le retour arrière sur 1 niveau (ou pile)
    uint8_t parent_count;
} MenuContext;

void Menu_Init(MenuContext *ctx, const MenuItem *root, uint8_t count);
void Menu_Move(MenuContext *ctx, int8_t delta); // +1 ou -1 depuis l'encodeur
void Menu_Select(MenuContext *ctx);             // Appelé sur interruption bouton PC8
void Menu_RenderOLED(const MenuContext *ctx);
void Menu_BackAction(void);

#endif
