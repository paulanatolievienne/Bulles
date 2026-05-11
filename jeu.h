#ifndef JEU_H
#define JEU_H

#include <allegro.h>

/* ================================================================ constantes */
#define LARGEUR    800
#define HAUTEUR    600
#define MAX_TIRS     120
#define MAX_BULLES   50
#define MAX_LEVELS   4

#define VY_BOUNCE    (-30)
#define BOSS_HP_MAX  30

/* highscores objectifs */
#define HS_NIV1  8
#define HS_NIV2  18
#define HS_NIV3  36
#define HS_NIV4  66

/* sauvegarde parties */
#define SAVE_FILE        "sauvegardes.txt"
#define MAX_PSEUDO       32
#define MAX_SAUVEGARDES  50

/* tir normal 0.4s = 24 frames ; rafale 0.3s = 8 frames */
#define TIR_NORMAL   24
#define TIR_RAFALE   8
/* duree bonus 5s = 300 frames */
#define DUR_BONUS    300

/* taille Homer agrandie */
#define HOMER_W      65
#define HOMER_H      65

/* laser boss : toutes les 10s = 600 frames, dure 2s = 120 frames */
#define LASER_INTERVAL  600
#define LASER_DUREE     120
#define LASER_LARGEUR   5

/* armes tombantes (niveaux 2 et 3) */
#define BONUS_RAFALE   1
#define BONUS_BOUCLIER 2
#define BONUS_TRIPLE   3
#define BONUS_RAYON    15   /* rayon visuel et de collision en px */
#define BONUS_VY       3    /* vitesse de chute en px/frame       */
#define BONUS_CHANCE   35   /* probabilite en % de drop par bulle */

typedef struct NoeudBonus {
    int x, y, type, actif;
    struct NoeudBonus *suivant;
} NoeudBonus;

typedef struct {
    NoeudBonus *tete;
    int compte;
} ListeBonus;

typedef struct NoeudEclair {
    int x, y_top, frames;
    struct NoeudEclair *suivant;
} NoeudEclair;

typedef struct {
    NoeudEclair *tete;
    int compte;
} ListeEclair;

/* ================================================================ types */
typedef struct { int x,y,vx,vy,taille,active,hp; } Bulle;
typedef struct { int x,y,vx,vy,active; } Tir;

typedef struct {
    BITMAP *menu_bg, *nuages_bg, *bg[4];
    BITMAP *homer, *homer_immortel;
    BITMAP *homer_droite, *homer_gauche;
    BITMAP *choix_maggie, *choix_marge;
    BITMAP *donut, *bulle_img, *boss_img, *feu_img;
    BITMAP *gameover_bg, *youwinn_bg, *highscore_bg;
    BITMAP *cd_attentifs, *cd_trois, *cd_deux, *cd_un;
    SAMPLE *musique_menu;
    SAMPLE *son_countdown;
    SAMPLE *son_laser;
    SAMPLE *son_niveau_gagne;
    int voice;
} Assets;

/* ================================================================ prototypes */
int  rayon_bulles(int t);

void musique_start(Assets *a);
void musique_stop(Assets *a);

void charger_scores(int s[MAX_LEVELS]);
int  charger_hs(int niv);
void sauvegarder_hs(int niv, int score);

void sauvegarder_partie(const char *pseudo, int niv, int score);
int  charger_partie(const char *pseudo, int *niv_out, int *score_out);
void reprendre_partie(BITMAP *bg, char *pseudo_out, int maxlen, int *niv_out, int *score_out);

void grd_texte(BITMAP *dst, const char *txt, int cx, int cy, int sc, int col);
void afficher_splash(BITMAP *bg, Assets *a);
void compte_a_rebours(BITMAP *buf, Assets *a);
void saisir_pseudo(BITMAP *bg, char *pseudo, int maxlen, int *perso_out, Assets *a);
void afficher_victoire(BITMAP *buf, BITMAP *bg, BITMAP *win_bg, int score, const char *pseudo);
void afficher_gameover(BITMAP *buf, BITMAP *go_bg, int score, int niv, const char *pseudo, Assets *a);
void afficher_timeout(BITMAP *buf, BITMAP *go_bg, int score, int niv, const char *pseudo, Assets *a);

int  menu(Assets *a);
void choisir_niveau(BITMAP *bg, int *niv_out, int *score_out);
void afficher_regles(BITMAP *bg);
void afficher_highscores(BITMAP *hs_bg);

int  compter_bulles(Bulle *b);
void apparition_bulles(Bulle *b, int niv);
void separer_bulle(Bulle *b, int idx);

void bonus_boutons(BITMAP *buf,
    int used_r, int used_b, int used_v,
    int active_r, int active_b, int active_v,
    int timer_r, int timer_b, int timer_v);

int jouer_niveau(Assets *a, int niv, int *score_total, const char *pseudo, int *bonus_used, int perso);
int jouer_niveau_2joueurs(Assets *a, int niv, int *score_total, const char *pseudo1, const char *pseudo2, int perso1, int perso2);

#endif /* JEU_H */