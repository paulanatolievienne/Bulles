#include <allegro.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ================================================================ constantes */
#define LARGEUR      800
#define HAUTEUR      600
#define MAX_LEVELS   4

#define VY_BOUNCE    (-30)
#define BOSS_HP_MAX  30

/* highscores objectifs */
#define HS_NIV1  8
#define HS_NIV2  18
#define HS_NIV3  36
#define HS_NIV4  66

/* tir normal 0.4s = 24 frames ; rafale 0.3s = 18 frames */
#define TIR_NORMAL   24
#define TIR_RAFALE   8
/* duree bonus 5s = 300 frames */
#define DUR_BONUS    300

/* ================================================================ types listes chainees */

/**
 * @brief Noeud de la liste chainee des bulles.
 */
typedef struct NoeudBulle {
    int x, y, vx, vy, taille, hp;
    int actif; /* 0 = a supprimer au prochain nettoyage */
    struct NoeudBulle *suivant;
} NoeudBulle;

/**
 * @brief Liste chainee de bulles.
 */
typedef struct {
    NoeudBulle *tete;
    int compte; /* nombre de noeuds actifs */
} ListeBulles;

/**
 * @brief Noeud de la liste chainee des tirs.
 */
typedef struct NoeudTir {
    int x, y, vx, vy;
    int actif;
    struct NoeudTir *suivant;
} NoeudTir;

/**
 * @brief Liste chainee de tirs.
 */
typedef struct {
    NoeudTir *tete;
    int compte;
} ListeTirs;

typedef struct {
    BITMAP *menu_bg, *nuages_bg, *bg[4];
    BITMAP *homer, *homer_immortel;
    BITMAP *donut, *bulle_img, *boss_img, *feu_img;
    BITMAP *gameover_bg, *youwinn_bg, *highscore_bg;
    BITMAP *cd_attentifs, *cd_trois, *cd_deux, *cd_un;
} Assets;

/* ================================================================ utilitaires */
static int bubble_radius(int t){
    int tab[][2]={{2,30},{4,40},{8,50},{16,60},{32,80}};
    for(int i=0;i<5;i++) if(tab[i][0]==t) return tab[i][1];
    return 40;
}

/* ================================================================ highscores */
static void load_scores(int s[MAX_LEVELS]){
    for(int i=0;i<MAX_LEVELS;i++) s[i]=0;
    FILE *f=fopen("highscore.txt","r");
    if(f){for(int i=0;i<MAX_LEVELS;i++) fscanf(f,"%d",&s[i]);fclose(f);}
}
static int load_hs(int niv){int s[MAX_LEVELS];load_scores(s);return s[niv-1];}
static void save_hs(int niv,int score){
    int s[MAX_LEVELS];load_scores(s);
    if(score>s[niv-1])s[niv-1]=score;
    FILE *f=fopen("highscore.txt","w");
    if(f){for(int i=0;i<MAX_LEVELS;i++)fprintf(f,"%d ",s[i]);fclose(f);}
}

/* ================================================================ texte big */
static void big_text(BITMAP *dst,const char *txt,int cx,int cy,int sc,int col){
    int len=strlen(txt);
    int sx=cx-len*8*sc/2,sy=cy-8*sc/2;
    int off[8][2]={{-sc,0},{sc,0},{0,-sc},{0,sc},{-sc,-sc},{sc,-sc},{-sc,sc},{sc,sc}};
    for(int o=0;o<8;o++)
        for(int i=0;i<len;i++)
            for(int py=0;py<8;py++) for(int px=0;px<8;px++)
                textprintf_ex(dst,font,sx+i*8*sc+px*sc+off[o][0],sy+py*sc+off[o][1],makecol(0,0,0),-1,"%c",txt[i]);
    for(int i=0;i<len;i++)
        for(int py=0;py<8;py++) for(int px=0;px<8;px++)
            textprintf_ex(dst,font,sx+i*8*sc+px*sc,sy+py*sc,col,-1,"%c",txt[i]);
}

/* ================================================================ splash */
static void show_splash(BITMAP *bg){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    while(keypressed())readkey();
    int t=0;
    while(!key[KEY_ENTER]&&!key[KEY_ESC]){
        clear_bitmap(buf);
        stretch_sprite(buf,bg,0,0,LARGEUR,HAUTEUR);
        if((t/30)%2==0)
            textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR-40,makecol(255,220,0),-1,"Appuyez sur ENTREE pour jouer");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);
        rest(16);t++;
    }
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ countdown */
static void countdown(BITMAP *buf,Assets *a){
    if(a->cd_attentifs){clear_bitmap(buf);stretch_sprite(buf,a->cd_attentifs,0,0,LARGEUR,HAUTEUR);blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(2000);}
    if(a->cd_trois)    {clear_bitmap(buf);stretch_sprite(buf,a->cd_trois,0,0,LARGEUR,HAUTEUR);blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(1000);}
    if(a->cd_deux)     {clear_bitmap(buf);stretch_sprite(buf,a->cd_deux,0,0,LARGEUR,HAUTEUR);blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(1000);}
    if(a->cd_un)       {clear_bitmap(buf);stretch_sprite(buf,a->cd_un,0,0,LARGEUR,HAUTEUR);blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(2000);}
}

/* ================================================================ pseudo */
static void saisir_pseudo(BITMAP *bg,char *pseudo,int maxlen){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    int len=0;pseudo[0]='\0';
    while(keypressed())readkey();
    int pw=400,ph=180,px=(LARGEUR-pw)/2,py=(HAUTEUR-ph)/2,blink=0;
    while(1){
        blink++;
        if(keypressed()){
            int k=readkey();int asc=k&0xFF;int sc=(k>>8)&0xFF;
            if(sc==KEY_ENTER&&len>0)break;
            else if(sc==KEY_BACKSPACE&&len>0)pseudo[--len]='\0';
            else if(asc>=32&&asc<127&&len<maxlen-1){pseudo[len++]=(char)asc;pseudo[len]='\0';}
        }
        clear_bitmap(buf);stretch_sprite(buf,bg,0,0,LARGEUR,HAUTEUR);
        rectfill(buf,px,py,px+pw,py+ph,makecol(0,0,0));
        rect(buf,px,py,px+pw,py+ph,makecol(255,220,0));
        textprintf_centre_ex(buf,font,LARGEUR/2,py+20,makecol(255,220,0),-1,"ENTREZ VOTRE PSEUDO");
        hline(buf,px+10,py+40,px+pw-10,makecol(255,220,0));
        char disp[64];
        snprintf(disp,sizeof(disp),(blink/30)%2==0?"%s_":"%s ",pseudo);
        textprintf_centre_ex(buf,font,LARGEUR/2,py+80,makecol(255,255,255),-1,"%s",disp);
        textprintf_centre_ex(buf,font,LARGEUR/2,py+140,makecol(180,180,180),-1,"ENTREE pour valider");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(16);
    }
    while(key[KEY_ENTER])rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ victoire */
static void show_victory(BITMAP *buf,BITMAP *bg,BITMAP *win_bg,int score,const char *pseudo){
    int t=0;
    while(!key[KEY_ENTER]&&!key[KEY_ESC]&&t<600){
        clear_bitmap(buf);
        stretch_sprite(buf,win_bg?win_bg:bg,0,0,LARGEUR,HAUTEUR);
        srand(t*7+42);
        for(int i=0;i<40;i++){
            int sx=rand()%LARGEUR,sy=(rand()%HAUTEUR+t*3)%HAUTEUR;
            int col;switch(i%4){case 0:col=makecol(255,220,0);break;case 1:col=makecol(255,100,100);break;case 2:col=makecol(100,255,100);break;default:col=makecol(100,200,255);}
            circlefill(buf,sx,sy,5,col);
        }
        if((t/20)%2==0)big_text(buf,"VICTOIRE !",LARGEUR/2,HAUTEUR/2-60,4,makecol(255,220,0));
        textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR/2+20,makecol(255,255,255),-1,"Bravo %s !",pseudo);
        textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR/2+45,makecol(255,220,0),-1,"Score final : %d",score);
        textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR-40,makecol(200,200,200),-1,"ENTREE pour revenir au menu");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(16);t++;
    }
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
}

/* ================================================================ gameover / timeout */
static void show_gameover(BITMAP *buf,BITMAP *go_bg,int score,int niv,const char *pseudo){
    save_hs(niv,score);
    while(!key[KEY_ENTER]&&!key[KEY_ESC]){
        clear_bitmap(buf);
        if(go_bg)stretch_sprite(buf,go_bg,0,0,LARGEUR,HAUTEUR);else clear_to_color(buf,makecol(20,0,0));
        int gy=HAUTEUR/2+80;
        textprintf_centre_ex(buf,font,LARGEUR/2,gy,   makecol(255,255,255),-1,"Dommage %s...",pseudo);
        textprintf_centre_ex(buf,font,LARGEUR/2,gy+20,makecol(255,255,255),-1,"Score : %d",score);
        textprintf_centre_ex(buf,font,LARGEUR/2,gy+40,makecol(255,220,0),-1,"Meilleur score Niv %d : %d",niv,load_hs(niv));
        textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR-30,makecol(200,200,200),-1,"ENTREE = menu");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(16);
    }
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
}
static void show_timeout(BITMAP *buf,BITMAP *go_bg,int score,int niv,const char *pseudo){
    save_hs(niv,score);
    while(!key[KEY_ENTER]&&!key[KEY_ESC]){
        clear_bitmap(buf);
        if(go_bg)stretch_sprite(buf,go_bg,0,0,LARGEUR,HAUTEUR);else clear_to_color(buf,makecol(20,0,0));
        int gy=HAUTEUR/2+60;
        big_text(buf,"TEMPS ECOULE !",LARGEUR/2,HAUTEUR/2-40,3,makecol(255,80,0));
        textprintf_centre_ex(buf,font,LARGEUR/2,gy,   makecol(255,255,255),-1,"%s - Score : %d",pseudo,score);
        textprintf_centre_ex(buf,font,LARGEUR/2,gy+20,makecol(255,220,0),-1,"Meilleur score Niv %d : %d",niv,load_hs(niv));
        textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR-30,makecol(200,200,200),-1,"ENTREE = menu");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(16);
    }
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
}

/* ================================================================ menu */
static int menu(BITMAP *bg){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    int choix=0;
    const char *items[5]={"JOUER","CHOISIR NIVEAU","REGLES DU JEU","HIGHSCORE","QUITTER"};
    while(key[KEY_ENTER])rest(10);
    int cx=LARGEUR/2;
    while(!key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg)stretch_sprite(buf,bg,0,0,LARGEUR,HAUTEUR);else clear_to_color(buf,makecol(0,0,120));
        for(int i=0;i<5;i++){
            int iy=145+i*52;
            if(choix==i)textprintf_centre_ex(buf,font,cx,iy,makecol(255,255,0),-1,"> %s <",items[i]);
            else        textprintf_centre_ex(buf,font,cx,iy,makecol(255,220,0),-1,"%s",items[i]);
        }
        hline(buf,cx-120,HAUTEUR-45,cx+120,makecol(200,170,0));
        textprintf_centre_ex(buf,font,cx,HAUTEUR-30,makecol(200,170,0),-1,"HAUT / BAS   ENTREE");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);
        if(key[KEY_DOWN]){choix=(choix+1)%5;rest(180);}
        if(key[KEY_UP])  {choix=(choix+4)%5;rest(180);}
        if(key[KEY_ENTER]){destroy_bitmap(buf);return choix;}
        rest(16);
    }
    destroy_bitmap(buf);return 4;
}

/* ================================================================ choisir niveau */
static void choisir_niveau(BITMAP *bg,int *niv_out,int *score_out){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    int choix=0;
    while(key[KEY_ENTER])rest(10);
    int seuils[4]={0,HS_NIV1,HS_NIV2,HS_NIV3};
    const char *labels[5]={"NIVEAU 1","NIVEAU 2","NIVEAU 3","BOSS","RETOUR"};
    int cx=LARGEUR/2;
    while(!key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg)stretch_sprite(buf,bg,0,0,LARGEUR,HAUTEUR);else clear_to_color(buf,makecol(0,0,120));

        for(int i=0;i<5;i++){
            int iy=140+i*60;
            if(choix==i)textprintf_centre_ex(buf,font,cx,iy,makecol(255,255,0),-1,"> %s <",labels[i]);
            else        textprintf_centre_ex(buf,font,cx,iy,makecol(255,220,0),-1,"%s",labels[i]);
            if(i<4){
                if(choix==i)textprintf_centre_ex(buf,font,cx,iy+18,makecol(180,255,180),-1,"score depart: %d",seuils[i]);
                else        textprintf_centre_ex(buf,font,cx,iy+18,makecol(180,160,80),-1,"score depart: %d",seuils[i]);
            }
        }
        hline(buf,cx-120,HAUTEUR-45,cx+120,makecol(200,170,0));
        textprintf_centre_ex(buf,font,cx,HAUTEUR-30,makecol(200,170,0),-1,"HAUT / BAS   ENTREE");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);
        if(key[KEY_DOWN]){choix=(choix+1)%5;rest(180);}
        if(key[KEY_UP])  {choix=(choix+4)%5;rest(180);}
        if(key[KEY_ENTER]){
            *niv_out  =(choix<4)?choix+1:0;
            *score_out=(choix<4)?seuils[choix]:0;
            while(key[KEY_ENTER])rest(10);
            destroy_bitmap(buf);return;
        }
        rest(16);
    }
    while(key[KEY_ESC])rest(10);
    *niv_out=0;*score_out=0;
    destroy_bitmap(buf);
}

/* ================================================================ regles */
static void show_regles(BITMAP *bg){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    while(key[KEY_ENTER])rest(10);
    int cx=LARGEUR/2;
    const char *l[]={
        "REGLES DU JEU","",
        "- Evite les bulles !","- Tir auto toutes les 0.4s","",
        "Temps : Niv1=30s  Niv2=45s","       Niv3=60s  Boss=75s","",
        "- Invincible au debut du niveau","",
        "- Boss : 30 HP",""
        "BONUS (1 utilisation chacun) :","  Q = Rafale rouge  (5s)","  S = Invincible bleu ciel (5s)","  D = Triple tir violet (5s)","",
        "Bonne chance !","","ENTREE pour revenir"
    };
    int nb=sizeof(l)/sizeof(l[0]);
    while(!key[KEY_ENTER]&&!key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg)stretch_sprite(buf,bg,0,0,LARGEUR,HAUTEUR);else clear_to_color(buf,makecol(0,0,120));
        for(int i=1;i<nb;i++){
            int col=(i==nb-1)?makecol(200,170,0):makecol(255,220,0);
            textprintf_centre_ex(buf,font,cx,85+(i-1)*17,col,-1,"%s",l[i]);
        }
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(16);
    }
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ highscores */
static void show_highscores(BITMAP *hs_bg){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
    int cx=LARGEUR*3/4;
    const char *noms[4]={"Niveau 1","Niveau 2","Niveau 3","Boss"};
    int seuils[4]={HS_NIV1,HS_NIV2,HS_NIV3,HS_NIV4};
    while(!key[KEY_ENTER]&&!key[KEY_ESC]){
        clear_bitmap(buf);
        if(hs_bg)stretch_sprite(buf,hs_bg,0,0,LARGEUR,HAUTEUR);else clear_to_color(buf,makecol(200,200,200));
        big_text(buf,"MEILLEURS SCORES",cx,80,2,makecol(0,0,0));
        hline(buf,cx-160,115,cx+160,makecol(0,0,0));
        for(int i=0;i<MAX_LEVELS;i++){
            int sc=load_hs(i+1),iy=150+i*65;
            textprintf_centre_ex(buf,font,cx,iy,   makecol(0,0,0),-1,"%s  (objectif: %d)",noms[i],seuils[i]);
            if(sc>0)textprintf_centre_ex(buf,font,cx,iy+20,makecol(40,40,40),-1,"%d pts",sc);
            else    textprintf_centre_ex(buf,font,cx,iy+20,makecol(100,100,100),-1,"- aucun -");
        }
        hline(buf,cx-120,HAUTEUR-45,cx+120,makecol(0,0,0));
        textprintf_centre_ex(buf,font,cx,HAUTEUR-30,makecol(0,0,0),-1,"ENTREE pour revenir");
        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);rest(16);
    }
    while(key[KEY_ENTER]||key[KEY_ESC])rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ gestion liste chainee bulles */

/**
 * @brief Ajoute une bulle en tete de liste.
 * @return 1 si succes, 0 si echec malloc.
 */
static int bulles_ajouter(ListeBulles *l, int x, int y, int vx, int vy, int taille, int hp){
    NoeudBulle *n = malloc(sizeof(NoeudBulle));
    if(!n) return 0;
    n->x=x; n->y=y; n->vx=vx; n->vy=vy; n->taille=taille; n->hp=hp; n->actif=1;
    n->suivant = l->tete;
    l->tete = n;
    l->compte++;
    return 1;
}

/**
 * @brief Supprime les noeuds inactifs et libere leur memoire.
 */
static void bulles_nettoyer(ListeBulles *l){
    NoeudBulle **p = &l->tete;
    while(*p){
        if(!(*p)->actif){
            NoeudBulle *tmp = *p;
            *p = tmp->suivant;
            free(tmp);
            l->compte--;
        } else {
            p = &(*p)->suivant;
        }
    }
}

/**
 * @brief Libere tous les noeuds de la liste.
 */
static void bulles_liberer(ListeBulles *l){
    NoeudBulle *n = l->tete;
    while(n){
        NoeudBulle *tmp = n->suivant;
        free(n);
        n = tmp;
    }
    l->tete = NULL;
    l->compte = 0;
}

/* ================================================================ gestion liste chainee tirs */

/**
 * @brief Ajoute un tir en tete de liste.
 * @return 1 si succes, 0 si echec malloc.
 */
static int tirs_ajouter(ListeTirs *l, int x, int y, int vx, int vy){
    NoeudTir *n = malloc(sizeof(NoeudTir));
    if(!n) return 0;
    n->x=x; n->y=y; n->vx=vx; n->vy=vy; n->actif=1;
    n->suivant = l->tete;
    l->tete = n;
    l->compte++;
    return 1;
}

/**
 * @brief Supprime les noeuds inactifs et libere leur memoire.
 */
static void tirs_nettoyer(ListeTirs *l){
    NoeudTir **p = &l->tete;
    while(*p){
        if(!(*p)->actif){
            NoeudTir *tmp = *p;
            *p = tmp->suivant;
            free(tmp);
            l->compte--;
        } else {
            p = &(*p)->suivant;
        }
    }
}

/**
 * @brief Libere tous les noeuds de la liste.
 */
static void tirs_liberer(ListeTirs *l){
    NoeudTir *n = l->tete;
    while(n){
        NoeudTir *tmp = n->suivant;
        free(n);
        n = tmp;
    }
    l->tete = NULL;
    l->compte = 0;
}

/* ================================================================ bulles : spawn et division */

/**
 * @brief Initialise la liste avec les bulles du niveau.
 */
static void spawn_bulles(ListeBulles *l, int niv){
    bulles_liberer(l);
    if(niv==4){
        int r=bubble_radius(32);
        bulles_ajouter(l, rand()%(LARGEUR-r*2)+r, rand()%150+50, (rand()%2?2:-2), VY_BOUNCE, 32, BOSS_HP_MAX);
    } else {
        int tailles[3][2]={{8,0},{8,4},{16,8}};
        int nb[3]={1,2,2};
        for(int i=0;i<nb[niv-1];i++){
            int t=tailles[niv-1][i], r=bubble_radius(t);
            bulles_ajouter(l, rand()%(LARGEUR-r*2)+r, rand()%150+50, (rand()%2?2:-2), VY_BOUNCE, t, 1);
        }
    }
}

/**
 * @brief Ajoute deux bulles filles lors de la division d'une bulle.
 */
static void split_bulle(ListeBulles *l, NoeudBulle *b){
    int ns = b->taille / 2;
    if(ns < 2) return;
    bulles_ajouter(l, b->x, b->y, -2, VY_BOUNCE, ns, 1);
    bulles_ajouter(l, b->x, b->y,  2, VY_BOUNCE, ns, 1);
}

/* ================================================================ boutons bonus */
static void draw_bonus_buttons(BITMAP *buf,
    int used_r,int used_b,int used_v,
    int active_r,int active_b,int active_v,
    int timer_r,int timer_b,int timer_v)
{
    int cy=HAUTEUR-35;
    int cxs[3]={LARGEUR-130,LARGEUR-80,LARGEUR-30};
    int cols[3];
    cols[0]=used_r?makecol(80,80,80):(active_r?makecol(255,80,80)  :makecol(200,50,50));
    cols[1]=used_b?makecol(80,80,80):(active_b?makecol(80,220,255) :makecol(50,150,200));
    cols[2]=used_v?makecol(80,80,80):(active_v?makecol(210,100,255):makecol(150,80,200));
    const char *ltrs[3]={"Q","S","D"};
    int timers[3]={timer_r,timer_b,timer_v};
    int actives[3]={active_r,active_b,active_v};
    for(int i=0;i<3;i++){
        circlefill(buf,cxs[i],cy,22,cols[i]);
        circle(buf,cxs[i],cy,22,makecol(255,255,255));
        textprintf_centre_ex(buf,font,cxs[i],cy-3,makecol(255,255,255),-1,"%s",ltrs[i]);
        if(actives[i])
            textprintf_centre_ex(buf,font,cxs[i],cy+10,makecol(255,255,0),-1,"%ds",timers[i]/60+1);
    }
}

/* ================================================================ jeu niveau */
static int play_niveau(Assets *a,int niv,int *score_total,const char *pseudo,int *bonus_used){
    BITMAP *buf=create_bitmap(LARGEUR,HAUTEUR);
    BITMAP *bg=a->bg[niv-1]?a->bg[niv-1]:a->bg[0];

    int temps[4]={30,45,60,75};
    int frames_left=temps[niv-1]*60;

    const int HW=50,HH=50;
    int hx=LARGEUR/2,hy=HAUTEUR-HH;

    /* listes chainees */
    ListeTirs  tirs   = {NULL, 0};
    ListeBulles bulles = {NULL, 0};
    spawn_bulles(&bulles, niv);

    int boss_hp=(niv==4)?BOSS_HP_MAX:0;
    int boss_shoot=0;

    int gameover=0,gagne=0,timeout=0;
    int immortal=1,immortal_debut=120;

    int active_r=0,active_b=0,active_v=0;
    int timer_r=0,timer_b=0,timer_v=0;

    int tir_compteur=0;
    int score_niv=0;

    countdown(buf,a);

    while(!key[KEY_ESC]&&!gameover&&!gagne&&!timeout){

        if(--frames_left<=0){timeout=1;continue;}

        /* deplacement */
        if(key[KEY_LEFT]) hx-=8;
        if(key[KEY_RIGHT])hx+=8;
        if(hx<0)hx=0;if(hx>LARGEUR-HW)hx=LARGEUR-HW;

        /* activation bonus */
        if(key[KEY_Q]&&!bonus_used[0]&&!active_r){active_r=1;timer_r=DUR_BONUS;bonus_used[0]=1;}
        if(key[KEY_S]&&!bonus_used[1]&&!active_b){active_b=1;timer_b=DUR_BONUS;bonus_used[1]=1;}
        if(key[KEY_D]&&!bonus_used[2]&&!active_v){active_v=1;timer_v=DUR_BONUS;bonus_used[2]=1;}

        /* decompte bonus */
        if(active_r){timer_r--;if(timer_r<=0)active_r=0;}
        if(active_b){timer_b--;if(timer_b<=0)active_b=0;}
        if(active_v){timer_v--;if(timer_v<=0)active_v=0;}

        /* invincibilite : debut de niveau OU bonus bleu */
        if(immortal_debut>0){immortal_debut--;immortal=1;}
        else{immortal=active_b?1:0;}

        /* tir automatique */
        int interval=active_r?TIR_RAFALE:TIR_NORMAL;
        tir_compteur++;
        if(tir_compteur>=interval){
            tir_compteur=0;
            typedef struct{int vx,vy;}Dir;
            Dir dirs[3]={{0,-10},{-7,-7},{7,-7}};
            int nb_dirs=active_v?3:1;
            for(int d=0;d<nb_dirs;d++)
                tirs_ajouter(&tirs, hx+HW/2, hy, dirs[d].vx, dirs[d].vy);
        }

        /* mise a jour tirs */
        for(NoeudTir *t=tirs.tete; t!=NULL; t=t->suivant){
            if(!t->actif)continue;
            t->x+=t->vx; t->y+=t->vy;
            if(t->y<0||t->x<0||t->x>LARGEUR) t->actif=0;
        }
        tirs_nettoyer(&tirs);

        /* mise a jour bulles */
        for(NoeudBulle *b=bulles.tete; b!=NULL; b=b->suivant){
            if(!b->actif)continue;
            int r=bubble_radius(b->taille);
            b->vy+=1;
            b->x+=b->vx; b->y+=b->vy;
            if(b->y>=HAUTEUR-r*2){b->y=HAUTEUR-r*2;b->vy=VY_BOUNCE;}
            if(b->y<0)           {b->y=0;b->vy=1;}
            if(b->x<0)           {b->x=0;b->vx=-b->vx;}
            if(b->x>LARGEUR-r*2) {b->x=LARGEUR-r*2;b->vx=-b->vx;}
        }

        /* boss : lance 2 boules de feu toutes les 60 frames */
        if(niv==4){
            NoeudBulle *boss=NULL;
            for(NoeudBulle *b=bulles.tete; b!=NULL; b=b->suivant)
                if(b->actif&&b->taille==32){boss=b;break;}
            if(boss){
                boss_shoot++;
                if(boss_shoot>=60){
                    boss_shoot=0;
                    int rb=bubble_radius(32);
                    bulles_ajouter(&bulles, boss->x+rb, boss->y+rb, -3, 5, 2, 1);
                    bulles_ajouter(&bulles, boss->x+rb, boss->y+rb,  3, 5, 2, 1);
                }
            }
        }

        /* collisions tirs / bulles */
        for(NoeudBulle *b=bulles.tete; b!=NULL; b=b->suivant){
            if(!b->actif)continue;
            int r=bubble_radius(b->taille);
            for(NoeudTir *t=tirs.tete; t!=NULL; t=t->suivant){
                if(!t->actif)continue;
                if(t->x>b->x&&t->x<b->x+r*2&&
                   t->y>b->y&&t->y<b->y+r*2){
                    t->actif=0;
                    if(niv==4&&b->taille==32){
                        b->hp--; boss_hp=b->hp;
                        b->vy=VY_BOUNCE;
                        score_niv++;(*score_total)++;
                        if(b->hp<=0) b->actif=0;
                    } else {
                        score_niv++;(*score_total)++;
                        if(b->taille>2&&niv!=4) split_bulle(&bulles,b);
                        b->actif=0;
                    }
                    break;
                }
            }
        }
        /* nettoyage apres collisions : libere les noeuds inactifs */
        bulles_nettoyer(&bulles);
        tirs_nettoyer(&tirs);

        if(bulles.compte==0){gagne=1;continue;}

        /* collision joueur / bulles */
        if(!immortal){
            for(NoeudBulle *b=bulles.tete; b!=NULL&&!gameover; b=b->suivant){
                if(!b->actif)continue;
                int r=bubble_radius(b->taille);
                if(hx+HW>b->x&&hx<b->x+r*2&&
                   hy+HH>b->y&&hy<b->y+r*2) gameover=1;
            }
        }

        /* ===== RENDU ===== */
        clear_bitmap(buf);
        stretch_sprite(buf,bg,0,0,LARGEUR,HAUTEUR);
        stretch_sprite(buf,immortal?a->homer_immortel:a->homer,hx,hy,HW,HH);

        /* tirs */
        for(NoeudTir *t=tirs.tete; t!=NULL; t=t->suivant)
            if(t->actif) stretch_sprite(buf,a->donut,t->x,t->y,30,30);

        /* bulles */
        for(NoeudBulle *b=bulles.tete; b!=NULL; b=b->suivant){
            if(!b->actif)continue;
            int r=bubble_radius(b->taille),d=r*2;
            BITMAP *img=NULL;
            if(niv==4){img=(b->taille==32)?a->boss_img:a->feu_img;}
            else      {img=a->bulle_img;}
            if(img)stretch_sprite(buf,img,b->x,b->y,d,d);
            else{
                int col=(niv==4&&b->taille==32)?makecol(255,0,0):
                        (niv==4)?makecol(255,150,0):makecol(0,150,255);
                circlefill(buf,b->x+r,b->y+r,r,col);
            }
        }

        /* HUD */
        textprintf_ex(buf,font,10,10,makecol(255,255,255),-1,"Score: %d",*score_total);
        textprintf_ex(buf,font,10,22,makecol(255,255,0),-1,"Niveau: %d/%d",niv,MAX_LEVELS);
        textprintf_ex(buf,font,10,34,makecol(200,200,200),-1,"Joueur: %s",pseudo);
        int secs=frames_left/60;
        textprintf_ex(buf,font,LARGEUR-120,10,(secs<=10)?makecol(255,50,50):makecol(100,255,100),-1,"Temps: %d",secs);

        /* barre de vie boss */
        if(niv==4){
            int bw=400,bh=20,bx=(LARGEUR-bw)/2,by=10;
            int fw=(boss_hp*bw)/BOSS_HP_MAX;
            rectfill(buf,bx,by,bx+bw,by+bh,makecol(80,80,80));
            if(fw>0)rectfill(buf,bx,by,bx+fw,by+bh,makecol(220,0,0));
            rect(buf,bx,by,bx+bw,by+bh,makecol(255,255,255));
            textprintf_centre_ex(buf,font,LARGEUR/2,by+bh+6,makecol(255,50,50),-1,"BOSS HP : %d / %d",boss_hp,BOSS_HP_MAX);
        }

        if(immortal)
            textprintf_centre_ex(buf,font,LARGEUR/2,HAUTEUR-60,makecol(100,255,255),-1,"*** VOUS ETES INVINCIBLE ! ***");

        draw_bonus_buttons(buf,
            bonus_used[0],bonus_used[1],bonus_used[2],
            active_r,active_b,active_v,
            timer_r,timer_b,timer_v);

        blit(buf,screen,0,0,0,0,LARGEUR,HAUTEUR);
        rest(16);
    }

    /* liberation memoire des listes */
    bulles_liberer(&bulles);
    tirs_liberer(&tirs);

    int resultat;
    if(key[KEY_ESC]){
        resultat=-1;
    }else if(gagne){
        save_hs(niv,score_niv);
        if(niv<MAX_LEVELS)resultat=1;
        else{show_victory(buf,bg,a->youwinn_bg,*score_total,pseudo);resultat=2;}
    }else if(timeout){
        show_timeout(buf,a->gameover_bg,score_niv,niv,pseudo);resultat=0;
    }else{
        show_gameover(buf,a->gameover_bg,score_niv,niv,pseudo);resultat=0;
    }

    destroy_bitmap(buf);
    return resultat;
}
