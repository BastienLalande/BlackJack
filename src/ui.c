#include "ui.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>

/* Résolution de référence indépendante de la taille réelle de la fenêtre. */
#define LOGICAL_WIDTH 1280
#define LOGICAL_HEIGHT 720
#define RENDER_SCALE 2
#define WINDOW_ICON_SIZE 64

#define SCREEN_WIDTH LOGICAL_WIDTH
#define SCREEN_HEIGHT LOGICAL_HEIGHT

static const Color DARK_GREEN_COLOR = {15, 75, 53, 255};
static const Color GOLD_COLOR = {245, 196, 74, 255};
static const Color CARD_RED_COLOR = {185, 48, 55, 255};
static const Color TEXT_LIGHT_COLOR = {246, 245, 231, 255};
static const Color CARD_INK_COLOR = {31, 45, 47, 255};
static const Color BACK_BLUE_COLOR = {18, 55, 76, 255};

/* Surface rendue en haute résolution puis réduite à la taille logique à l'écran. */
static RenderTexture2D target = { 0 };
static Font ui_font = { 0 };

static void draw_ui_text(const char *text, int x, int y, int size, Color color)
{
    if (ui_font.texture.id != 0) {
        DrawTextEx(ui_font, text, (Vector2){(float)x, (float)y},
                   (float)size, 1.0f, color);
    } else {
        DrawText(text, x, y, size, color);
    }
}

static int measure_ui_text(const char *text, int size)
{
    if (ui_font.texture.id != 0) {
        return (int)ceilf(MeasureTextEx(ui_font, text, (float)size, 1.0f).x);
    }
    return MeasureText(text, size);
}

/* Convertit les coordonnées de souris réelles en coordonnées de la surface logique,
   en tenant compte de la mise à l'échelle et des bandes de centrage. */
static Vector2 GetVirtualMousePosition(void) {
    Vector2 mouse = GetMousePosition();
    /* Choisit l'échelle uniforme la plus grande qui tient dans la fenêtre. */
    float scale = (float)GetScreenWidth() / LOGICAL_WIDTH;
    if ((float)GetScreenHeight() / LOGICAL_HEIGHT < scale) {
        scale = (float)GetScreenHeight() / LOGICAL_HEIGHT;
    }
    float offsetX = (GetScreenWidth() - (LOGICAL_WIDTH * scale)) * 0.5f;
    float offsetY = (GetScreenHeight() - (LOGICAL_HEIGHT * scale)) * 0.5f;

    /* Retire le décalage d'affichage puis inverse la mise à l'échelle. */
    return (Vector2){ (mouse.x - offsetX) / scale, (mouse.y - offsetY) / scale };
}

/* Vérifie si la souris logique est à l'intérieur du rectangle d'un bouton. */
static bool point_in_button(Rectangle button)
{
    return CheckCollisionPointRec(GetVirtualMousePosition(), button);
}

/* Signale un clic gauche sur un bouton uniquement si le curseur le survole. */
static bool clicked_button(Rectangle button)
{
    return point_in_button(button) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/* Dessine un bouton avec un état visuel adapté au survol et à sa disponibilité. */
static void draw_button(Rectangle bounds, const char *label, bool enabled)
{
    bool hovered = point_in_button(bounds);
    /* Les boutons désactivés sont grisés ; les boutons actifs réagissent au survol. */
    Color background = enabled ? (hovered ? GOLD_COLOR : DARK_GREEN_COLOR) : (Color){80, 85, 82, 255};
    Color foreground = enabled && hovered ? DARK_GREEN_COLOR : TEXT_LIGHT_COLOR;

    DrawRectangleRounded(bounds, 0.18f, 8, background);
    DrawRectangleRoundedLines(bounds, 0.18f, 8, enabled ? GOLD_COLOR : GRAY);
    int text_width = measure_ui_text(label, 20);
    draw_ui_text(label, (int)(bounds.x + (bounds.width - text_width) / 2),
                 (int)(bounds.y + (bounds.height - 20) / 2), 20, foreground);
}

static void draw_position_label(const char *label, int y)
{
    Rectangle bounds = {550, (float)y, 180, 30};
    DrawRectangleRounded(bounds, 0.30f, 8, (Color){10, 48, 39, 245});
    DrawRectangleRoundedLines(bounds, 0.30f, 8, (Color){191, 146, 59, 255});
    int text_width = measure_ui_text(label, 19);
    draw_ui_text(label, (SCREEN_WIDTH - text_width) / 2, y + 5, 19, GOLD_COLOR);
}

/* Retourne l'abréviation affichée pour un rang, ou '?' pour une valeur invalide. */
static const char *rank_name(int value)
{
    static const char *names[] = {
        "", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"
    };
    return value >= 1 && value <= 13 ? names[value] : "?";
}

/* Dessine les quatre enseignes avec des formes géométriques lisibles. */
static void draw_suit(Suit suit, float cx, float cy, float radius, Color ink)
{
    float r = radius * 0.48f;

    switch (suit) {
    case COEUR:
        DrawCircle((int)(cx - r), (int)(cy - r * 0.20f), r, ink);
        DrawCircle((int)(cx + r), (int)(cy - r * 0.20f), r, ink);
        DrawTriangle((Vector2){cx - radius, cy}, (Vector2){cx + radius, cy},
                     (Vector2){cx, cy + radius * 1.20f}, ink);
        break;
    case CARREAU:
        DrawTriangle((Vector2){cx, cy - radius}, (Vector2){cx - radius * 0.78f, cy},
                     (Vector2){cx, cy + radius}, ink);
        DrawTriangle((Vector2){cx, cy - radius}, (Vector2){cx + radius * 0.78f, cy},
                     (Vector2){cx, cy + radius}, ink);
        break;
    case PIQUE:
        DrawTriangle((Vector2){cx, cy - radius}, (Vector2){cx - radius * 0.82f, cy + radius * 0.35f},
                     (Vector2){cx, cy + radius * 0.55f}, ink);
        DrawTriangle((Vector2){cx, cy - radius}, (Vector2){cx + radius * 0.82f, cy + radius * 0.35f},
                     (Vector2){cx, cy + radius * 0.55f}, ink);
        DrawRectangle((int)(cx - r * 0.25f), (int)(cy + radius * 0.35f),
                      (int)(r * 0.50f), (int)(radius * 0.65f), ink);
        DrawTriangle((Vector2){cx - radius * 0.55f, cy + radius},
                     (Vector2){cx + radius * 0.55f, cy + radius},
                     (Vector2){cx, cy + radius * 0.60f}, ink);
        break;
    case TREFLE:
        DrawCircle((int)cx, (int)(cy - r), r, ink);
        DrawCircle((int)(cx - r), (int)(cy + r * 0.20f), r, ink);
        DrawCircle((int)(cx + r), (int)(cy + r * 0.20f), r, ink);
        DrawRectangle((int)(cx - r * 0.25f), (int)(cy + r * 0.20f),
                      (int)(r * 0.50f), (int)(radius), ink);
        break;
    default:
        break;
    }
}

static void draw_card_pips(Card card, float x, float y, float width, float height, Color ink)
{
    float cx = x + width * 0.5f;
    float left = x + 23;
    float middle = x + width * 0.5f;
    float right = x + width - 23;
    float rows[] = {y + 38, y + 48, y + 58, y + 68, y + 78};
    float pip = 4.0f;

    if (card.value == 1) {
        draw_suit(card.suit, cx, y + height * 0.52f, 19.0f, ink);
        return;
    }

    if (card.value >= 11) {
        DrawRectangleRounded((Rectangle){x + 22, y + 31, 26, 38}, 0.20f, 6,
                             (Color){235, 226, 202, 255});
        DrawRectangleRoundedLines((Rectangle){x + 22, y + 31, 26, 38}, 0.20f, 6, ink);
        char center[2];
        center[0] = card.value == 11 ? 'J' : (card.value == 12 ? 'Q' : 'K');
        center[1] = '\0';
        int center_width = measure_ui_text(center, 16);
        draw_ui_text(center, (int)(x + 35 - center_width * 0.5f), (int)(y + 40), 16, ink);
        draw_suit(card.suit, cx, y + 60, 6.0f, ink);
        return;
    }

    switch (card.value) {
    case 2:
        draw_suit(card.suit, middle, rows[0], pip, ink);
        draw_suit(card.suit, middle, rows[4], pip, ink);
        break;
    case 3:
        draw_suit(card.suit, middle, rows[0], pip, ink);
        draw_suit(card.suit, middle, rows[2], pip, ink);
        draw_suit(card.suit, middle, rows[4], pip, ink);
        break;
    case 4:
        draw_suit(card.suit, left, rows[0], pip, ink);
        draw_suit(card.suit, right, rows[0], pip, ink);
        draw_suit(card.suit, left, rows[4], pip, ink);
        draw_suit(card.suit, right, rows[4], pip, ink);
        break;
    case 5:
        draw_suit(card.suit, left, rows[0], pip, ink);
        draw_suit(card.suit, right, rows[0], pip, ink);
        draw_suit(card.suit, middle, rows[2], pip, ink);
        draw_suit(card.suit, left, rows[4], pip, ink);
        draw_suit(card.suit, right, rows[4], pip, ink);
        break;
    case 6:
        for (int i = 0; i < 3; ++i) {
            draw_suit(card.suit, left, rows[i * 2], pip, ink);
            draw_suit(card.suit, right, rows[i * 2], pip, ink);
        }
        break;
    case 7:
        draw_suit(card.suit, left, rows[0], pip, ink);
        draw_suit(card.suit, right, rows[0], pip, ink);
        draw_suit(card.suit, left, rows[2], pip, ink);
        draw_suit(card.suit, right, rows[2], pip, ink);
        draw_suit(card.suit, middle, rows[1], pip, ink);
        draw_suit(card.suit, left, rows[4], pip, ink);
        draw_suit(card.suit, right, rows[4], pip, ink);
        break;
    case 8:
        draw_suit(card.suit, left, rows[0], pip, ink);
        draw_suit(card.suit, right, rows[0], pip, ink);
        draw_suit(card.suit, middle, rows[1], pip, ink);
        draw_suit(card.suit, left, rows[2], pip, ink);
        draw_suit(card.suit, right, rows[2], pip, ink);
        draw_suit(card.suit, middle, rows[3], pip, ink);
        draw_suit(card.suit, left, rows[4], pip, ink);
        draw_suit(card.suit, right, rows[4], pip, ink);
        break;
    case 9:
        for (int i = 0; i < 5; ++i) {
            if (i != 2) {
                draw_suit(card.suit, left, rows[i], pip, ink);
                draw_suit(card.suit, right, rows[i], pip, ink);
            } else {
                draw_suit(card.suit, middle, rows[i], pip, ink);
            }
        }
        break;
    case 10:
        for (int i = 0; i < 5; ++i) {
            draw_suit(card.suit, left, rows[i], pip, ink);
            draw_suit(card.suit, right, rows[i], pip, ink);
        }
        break;
    default:
        break;
    }
}

/* Dessine une carte visible ou son dos lorsqu'elle doit rester cachée. */
static void draw_card(Card card, float x, float y, bool hidden)
{
    const float width = 70;
    const float height = 100;

    if (hidden) {
        /* Le dos ne révèle ni le rang ni l'enseigne de la carte. */
        DrawRectangleRounded((Rectangle){x + 3, y + 4, width, height}, 0.12f, 8,
                             (Color){5, 38, 31, 180});
        DrawRectangleRounded((Rectangle){x, y, width, height}, 0.12f, 8, RAYWHITE);
        DrawRectangleRounded((Rectangle){x + 4, y + 4, width - 8, height - 8}, 0.10f, 8,
                             BACK_BLUE_COLOR);
        DrawRectangleRoundedLines((Rectangle){x + 8, y + 8, width - 16, height - 16},
                                  0.08f, 8, GOLD_COLOR);
        float cx = x + width * 0.5f;
        float cy = y + height * 0.5f;
        DrawTriangle((Vector2){cx, y + 18}, (Vector2){x + 12, cy},
                     (Vector2){cx, cy}, GOLD_COLOR);
        DrawTriangle((Vector2){cx, y + 18}, (Vector2){x + width - 12, cy},
                     (Vector2){cx, cy}, GOLD_COLOR);
        DrawTriangle((Vector2){x + 12, cy}, (Vector2){cx, y + height - 18},
                     (Vector2){cx, cy}, GOLD_COLOR);
        DrawTriangle((Vector2){x + width - 12, cy}, (Vector2){cx, y + height - 18},
                     (Vector2){cx, cy}, GOLD_COLOR);
        DrawTriangle((Vector2){cx, y + 29}, (Vector2){x + 22, cy},
                     (Vector2){cx, cy}, BACK_BLUE_COLOR);
        DrawTriangle((Vector2){cx, y + 29}, (Vector2){x + width - 22, cy},
                     (Vector2){cx, cy}, BACK_BLUE_COLOR);
        DrawTriangle((Vector2){x + 22, cy}, (Vector2){cx, y + height - 29},
                     (Vector2){cx, cy}, BACK_BLUE_COLOR);
        DrawTriangle((Vector2){x + width - 22, cy}, (Vector2){cx, y + height - 29},
                     (Vector2){cx, cy}, BACK_BLUE_COLOR);
        draw_suit(CARREAU, cx, cy, 7.0f, GOLD_COLOR);
        draw_suit(CARREAU, x + 17, y + 16, 3.0f, GOLD_COLOR);
        draw_suit(CARREAU, x + width - 17, y + height - 16, 3.0f, GOLD_COLOR);
        return;
    }

    DrawRectangleRounded((Rectangle){x + 3, y + 4, width, height}, 0.12f, 8,
                         (Color){4, 48, 34, 100});
    DrawRectangleRounded((Rectangle){x, y, width, height}, 0.12f, 8, RAYWHITE);
    DrawRectangleRoundedLines((Rectangle){x, y, width, height}, 0.12f, 8,
                              (Color){205, 207, 193, 255});
    DrawRectangleRoundedLines((Rectangle){x + 3, y + 3, width - 6, height - 6},
                              0.10f, 8, (Color){235, 232, 215, 255});
    Color ink = card.suit == COEUR || card.suit == CARREAU ? CARD_RED_COLOR : CARD_INK_COLOR;

    const char *rank = rank_name(card.value);
    draw_ui_text(rank, (int)x + 7, (int)y + 6, 20, ink);
    draw_suit(card.suit, x + 16, y + 27, 6.0f, ink);

    draw_card_pips(card, x, y, width, height, ink);
}

/* Centre une main horizontalement et dessine ses cartes avec un espacement constant. */
static void draw_hand(const Card *hand, size_t count, float y, bool hide_first)
{
    const float card_width = 70;
    const float spacing = 42;
    float total_width = count == 0 ? 0 : card_width + (float)(count - 1) * spacing;
    float x = (SCREEN_WIDTH - total_width) / 2;

    /* La seconde carte (index 1) du croupier est masquée pendant le tour du joueur. */
    for (size_t i = 0; i < count; ++i) {
        draw_card(hand[i], x + (float)i * spacing, y, hide_first && i == 1);
    }
}

static void draw_chair_part(float cx, float cy, float offset_x, float offset_y,
                            float width, float height, float angle, float scale,
                            Color color)
{
    float radians = angle * DEG2RAD;
    float part_x = cx + (offset_x * cosf(radians) - offset_y * sinf(radians)) * scale;
    float part_y = cy + (offset_x * sinf(radians) + offset_y * cosf(radians)) * scale;
    float scaled_width = width * scale;
    float scaled_height = height * scale;
    Rectangle bounds = {part_x - scaled_width * 0.5f,
                        part_y - scaled_height * 0.5f,
                        scaled_width, scaled_height};
    DrawRectanglePro(bounds, (Vector2){scaled_width * 0.5f, scaled_height * 0.5f},
                     angle, color);
}

static void draw_chair(float cx, float cy, float angle, float scale)
{
    draw_chair_part(cx, cy, 0, -19, 58, 20, angle, scale,
                    (Color){48, 30, 25, 255});
    draw_chair_part(cx, cy, 0, -19, 48, 11, angle, scale,
                    (Color){132, 66, 51, 255});
    draw_chair_part(cx, cy, 0, 0, 48, 31, angle, scale,
                    (Color){65, 43, 31, 255});
    draw_chair_part(cx, cy, 0, 0, 39, 23, angle, scale,
                    (Color){112, 52, 43, 255});
}

static void draw_drink(float x, float y)
{
    DrawLine((int)(x + 7), (int)(y + 16), (int)(x + 10), (int)(y + 31),
             (Color){208, 220, 213, 230});
    DrawLine((int)(x + 15), (int)(y + 16), (int)(x + 12), (int)(y + 31),
             (Color){208, 220, 213, 230});
    DrawRectangle((int)(x + 10), (int)(y + 30), 3, 10, (Color){208, 220, 213, 230});
    DrawLine((int)(x + 6), (int)(y + 41), (int)(x + 17), (int)(y + 41),
             (Color){208, 220, 213, 230});
    DrawRectangleRounded((Rectangle){x + 7, y + 12, 9, 5}, 0.25f, 4,
                         (Color){191, 130, 55, 255});
    DrawLine((int)(x + 6), (int)(y + 11), (int)(x + 17), (int)(y + 11),
             (Color){221, 231, 220, 230});
}

static void draw_chairs_around_table(void)
{
    for (int i = 0; i < 16; ++i) {
        float angle = (-90.0f + (float)i * 22.5f) * DEG2RAD;
        if (i == 8) {
            continue;
        }

        float radial_x = cosf(angle);
        float radial_y = sinf(angle);
        float normal_x = radial_x / 555.0f;
        float normal_y = radial_y / 245.0f;
        float normal_length = sqrtf(normal_x * normal_x + normal_y * normal_y);
        normal_x /= normal_length;
        normal_y /= normal_length;

        float x = 640 + 555 * radial_x + 34 * normal_x;
        float y = 340 + 245 * radial_y + 34 * normal_y;
        float outward_angle = atan2f(normal_y, normal_x) * RAD2DEG;
        draw_chair(x, y, outward_angle + 90, 0.78f);
    }
}

static void draw_casino_table(void)
{
    Color wall_top = {57, 43, 36, 255};
    Color wall_bottom = {31, 27, 25, 255};
    Color floor_top = {53, 36, 27, 255};
    Color floor_bottom = {29, 21, 18, 255};

    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, 570, wall_top, wall_bottom);
    for (int x = 70; x < SCREEN_WIDTH; x += 190) {
        DrawLine(x, 90, x, 540, (Color){78, 57, 46, 120});
        DrawLine(x + 4, 90, x + 4, 540, (Color){22, 21, 20, 100});
    }

    DrawRectangleGradientV(0, 570, SCREEN_WIDTH, SCREEN_HEIGHT - 570,
                           floor_top, floor_bottom);
    for (int y = 595; y < SCREEN_HEIGHT; y += 34) {
        DrawLine(0, y, SCREEN_WIDTH, y, (Color){100, 67, 45, 80});
    }
    for (int x = 100; x < SCREEN_WIDTH; x += 220) {
        DrawLine(x, 570, x - 65, SCREEN_HEIGHT, (Color){100, 67, 45, 55});
    }

    DrawEllipse(640, 340, 555, 245, (Color){34, 22, 18, 255});
    DrawEllipseLines(640, 340, 555, 245, (Color){128, 86, 51, 255});
    DrawEllipse(640, 340, 543, 233, (Color){112, 68, 38, 255});
    DrawEllipse(640, 340, 530, 220, GOLD_COLOR);
    DrawEllipse(640, 340, 520, 210, (Color){18, 82, 59, 255});
    DrawEllipseLines(640, 340, 514, 204, (Color){59, 126, 91, 255});

    draw_chairs_around_table();
    draw_drink(166, 314);
    draw_drink(1095, 314);
}

/* Configure Raylib, ouvre la fenêtre et crée la texture de rendu logique. */
bool ui_init(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Casino");

    if (!IsWindowReady()) {
        return false;
    }

    int font_codepoints[191];
    for (int i = 0; i < 95; ++i) {
        font_codepoints[i] = 32 + i;
    }
    for (int i = 0; i < 96; ++i) {
        font_codepoints[95 + i] = 160 + i;
    }
    ui_font = LoadFontEx(TextFormat("%sassets/Lato-SemiBold.ttf", GetApplicationDirectory()),
                         64, font_codepoints, 191);
    if (ui_font.texture.id == 0) {
        TraceLog(LOG_WARNING, "Impossible de charger assets/Lato-SemiBold.ttf ; police Raylib par defaut utilisee.");
    } else {
        SetTextureFilter(ui_font.texture, TEXTURE_FILTER_BILINEAR);
    }

    /* Crée une icône de carte en mémoire afin de ne pas dépendre d'un fichier externe. */
    Image icon = GenImageColor(WINDOW_ICON_SIZE, WINDOW_ICON_SIZE, DARK_GREEN_COLOR);
    if (icon.data != NULL) {
        /* Dessine une carte blanche bordée d'or et un losange rouge au centre. */
        ImageDrawRectangle(&icon, 12, 5, 40, 54, GOLD_COLOR);
        ImageDrawRectangle(&icon, 15, 8, 34, 48, RAYWHITE);
        ImageDrawTriangle(&icon, (Vector2){32, 18}, (Vector2){23, 31},
                          (Vector2){32, 44}, CARD_RED_COLOR);
        ImageDrawTriangle(&icon, (Vector2){32, 18}, (Vector2){41, 31},
                          (Vector2){32, 44}, CARD_RED_COLOR);
        SetWindowIcon(icon);
        UnloadImage(icon);
    } else {
        TraceLog(LOG_WARNING, "Impossible de generer l'icone de la fenetre.");
    }

    /* Le suréchantillonnage améliore la netteté des textes et des contours au redimensionnement. */
    target = LoadRenderTexture(LOGICAL_WIDTH * RENDER_SCALE, LOGICAL_HEIGHT * RENDER_SCALE);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    SetTargetFPS(60);
    return true;
}

/* Libère la texture de rendu et ferme la fenêtre Raylib. */
void ui_close(void)
{
    if (ui_font.texture.id != 0) {
        UnloadFont(ui_font);
        ui_font = (Font){ 0 };
    }
    UnloadRenderTexture(target);
    CloseWindow();
}

/* Demande à Raylib si la fermeture de la fenêtre a été demandée. */
bool ui_should_close(void)
{
    return WindowShouldClose();
}

/* Traduit les touches et clics en actions métier ; true indique un état à sauvegarder. */
bool ui_handle_input(Game *game)
{
    /* Échap laisse la fermeture à la boucle principale ; F11 bascule le plein écran. */
    if (IsKeyPressed(KEY_ESCAPE)) {
        return false;
    }

    if (IsKeyPressed(KEY_F11)) {
        ToggleFullscreen();
    }

    if (game->phase == GAME_BETTING) {
        if (game->balance == 0
            && clicked_button((Rectangle){ 540, 620, 200, 50 })) {
            game->balance = 100;
            game->bet = 10;
            return true;
        }

        /* Les boutons modifient la mise ; seule une action métier réussie est signalée. */
        if (clicked_button((Rectangle){ 470, 560, 65, 45 })) {
            return game_change_bet(game, -10);
        }
        if (clicked_button((Rectangle){ 545, 560, 45, 45 })) {
            return game_change_bet(game, -1);
        }
        if (clicked_button((Rectangle){ 600, 560, 80, 45 })) {
            /* Le montant ajouté fait passer la mise courante au solde total. */
            return game_change_bet(game, game->balance - game->bet);
        }
        if (clicked_button((Rectangle){ 690, 560, 45, 45 })) {
            return game_change_bet(game, 1);
        }
        if (clicked_button((Rectangle){ 745, 560, 65, 45 })) {
            return game_change_bet(game, 10);
        }
        if (clicked_button((Rectangle){ 540, 620, 200, 50 })) {
            return game_start_round(game);
        }
    } else if (game->phase == GAME_PLAYER_TURN) {
        if (clicked_button((Rectangle){ 490, 615, 140, 50 })) {
            return game_hit(game);
        }
        if (clicked_button((Rectangle){ 650, 615, 140, 50 })) {
            return game_stand(game);
        }
    } else if (game->phase == GAME_ROUND_OVER
                && clicked_button((Rectangle){ 500, 615, 280, 50 })) {
        /* Après une banqueroute, le bouton de manche suivante accorde un nouveau départ. */
        if (game->balance == 0) {
            game->balance = 100;
            game->bet = 10;
        }
        game->phase = GAME_BETTING;
        game->result = RESULT_NONE;
        game->player_count = 0;
        game->dealer_count = 0;
        return true;
    }

    return false;
}

/* Dessine le tapis, les mains, les informations et les commandes selon la phase de jeu. */
void ui_draw(const Game *game)
{
    /* Toutes les coordonnées et tous les éléments de jeu sont dessinés en taille logique. */
    BeginTextureMode(target);
    Camera2D render_camera = { 0 };
    render_camera.zoom = RENDER_SCALE;
    BeginMode2D(render_camera);
    draw_casino_table();
    
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, 90,
                           (Color){13, 35, 31, 255}, (Color){18, 48, 40, 255});
    DrawLine(0, 89, SCREEN_WIDTH, 89, GOLD_COLOR);
    draw_ui_text("BLACKJACK", 28, 30, 25, GOLD_COLOR);

    char status[128];
    snprintf(status, sizeof(status), "Jetons : %d    Victoires : %d    Défaites : %d",
             game->balance, game->wins, game->losses);
    int status_width = measure_ui_text(status, 18);
    draw_ui_text(status, (SCREEN_WIDTH - status_width) / 2, 35, 18, TEXT_LIGHT_COLOR);
    const char *brand = "LE CASINO DE BABA";
    int brand_width = measure_ui_text(brand, 23);
    draw_ui_text(brand, SCREEN_WIDTH - brand_width - 28, 32, 23, GOLD_COLOR);
    draw_position_label("CROUPIER", 121);
    draw_position_label("JOUEUR", 370);
    
    draw_hand(game->dealer_hand, game->dealer_count, 155,
              game->phase == GAME_PLAYER_TURN);
    draw_hand(game->player_hand, game->player_count, 405, false);

    /* Le total du croupier reste caché tant que le joueur peut encore agir. */
    if (game->dealer_count > 0 && game->phase != GAME_PLAYER_TURN) {
        snprintf(status, sizeof(status), "Total du croupier : %d",
                 game_hand_value(game->dealer_hand, game->dealer_count));
        draw_ui_text(status, 720, 175, 16, TEXT_LIGHT_COLOR);
    }
    if (game->player_count > 0) {
        snprintf(status, sizeof(status), "Votre total : %d",
                 game_hand_value(game->player_hand, game->player_count));
        draw_ui_text(status, 820, 426, 16, TEXT_LIGHT_COLOR);
    }

    DrawLine(150, 520, 1130, 520, (Color){154, 195, 164, 255});

    if (game->phase == GAME_BETTING) {
        if (game->balance == 0) {
            const char *message = "Plus de jetons ? Recevez 100 jetons pour rejouer.";
            int text_width = measure_ui_text(message, 20);
            draw_ui_text(message, (LOGICAL_WIDTH - text_width) / 2, 532, 20, TEXT_LIGHT_COLOR);
            draw_button((Rectangle){ 540, 620, 200, 50 }, "Recevoir 100 jetons", true);
        } else {
            // Affichage de la mise courante centrée
            snprintf(status, sizeof(status), "Mise : %d jetons", game->bet);
            int text_width = measure_ui_text(status, 20);
            draw_ui_text(status, (LOGICAL_WIDTH - text_width) / 2, 532, 20, TEXT_LIGHT_COLOR);

            // Boutons de modification de mise (-10, -1, All In, +1, +10)
            draw_button((Rectangle){ 470, 560, 65, 45 }, "-10", game->bet >= 10);
            draw_button((Rectangle){ 545, 560, 45, 45 }, "-1", game->bet >= 1);
            draw_button((Rectangle){ 600, 560, 80, 45 }, "All In", game->bet < game->balance);
            draw_button((Rectangle){ 690, 560, 45, 45 }, "+1", game->balance > game->bet);
            draw_button((Rectangle){ 745, 560, 65, 45 }, "+10", game->balance >= game->bet + 10);

            // Bouton Distribuer
            draw_button((Rectangle){ 540, 620, 200, 50 }, "Distribuer",
                        game->bet > 0 && game->bet <= game->balance);
        }

    } else if (game->phase == GAME_PLAYER_TURN) {
        snprintf(status, sizeof(status), "Mise en jeu : %d jetons", game->bet);
        int text_width = measure_ui_text(status, 20);
        draw_ui_text(status, (LOGICAL_WIDTH - text_width) / 2, 565, 20, TEXT_LIGHT_COLOR);

        draw_button((Rectangle){ 490, 615, 140, 50 }, "Tirer", true);
        draw_button((Rectangle){ 650, 615, 140, 50 }, "Rester", true);
    } else {
        /* Affiche le texte correspondant à l'issue enregistrée par le moteur de jeu. */
        const char *message = "Manche terminee";
        switch (game->result) {
        case RESULT_PLAYER_WIN: message = "Vous gagnez !"; break;
        case RESULT_DEALER_WIN: message = "Le croupier gagne."; break;
        case RESULT_PUSH: message = "Egalite : mise rendue."; break;
        case RESULT_BLACKJACK: message = "Blackjack ! Paiement 3:2."; break;
        case RESULT_NONE: break;
        }
        int msg_width = measure_ui_text(message, 23);
        draw_ui_text(message, (LOGICAL_WIDTH - msg_width) / 2, 560, 23, GOLD_COLOR);

        draw_button((Rectangle){ 500, 615, 280, 50 },
                    game->balance == 0 ? "Recevoir 100 jetons" : "Manche suivante",
                    true);
    }

    const char *footer = "Valeurs : figures = 10, As = 1 ou 11. Le croupier reste a 17. [F11] Plein ecran";
    int footer_width = measure_ui_text(footer, 14);
    draw_ui_text(footer, (LOGICAL_WIDTH - footer_width) / 2, 690, 14, TEXT_LIGHT_COLOR);
             
    EndMode2D();
    EndTextureMode();

    /* Affiche la texture logique centrée, avec une échelle uniforme sur l'écran réel. */
    BeginDrawing();
    ClearBackground(BLACK);

    float scale = (float)GetScreenWidth() / LOGICAL_WIDTH;
    float screenHeightRatio = (float)GetScreenHeight() / LOGICAL_HEIGHT;
    /* Conserve les proportions en limitant l'échelle à la dimension la plus contraignante. */
    if (screenHeightRatio < scale) {
        scale = screenHeightRatio;
    }

    float destWidth = LOGICAL_WIDTH * scale;
    float destHeight = LOGICAL_HEIGHT * scale;
    float destX = (GetScreenWidth() - destWidth) * 0.5f;
    float destY = (GetScreenHeight() - destHeight) * 0.5f;

    Rectangle sourceRec = { 0.0f, 0.0f, (float)target.texture.width, (float)-target.texture.height };
    Rectangle destRec = { destX, destY, destWidth, destHeight };
    Vector2 origin = { 0.0f, 0.0f };

    DrawTexturePro(target.texture, sourceRec, destRec, origin, 0.0f, WHITE);

    /* Présente l'image complète à l'écran. */
    EndDrawing();
}