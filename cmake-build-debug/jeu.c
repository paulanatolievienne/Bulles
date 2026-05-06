#include "jeu.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ================================================================ utilitaires */
int rayon_bulles(int t){
    int tab[][2] = {{2,30},{4,40},{8,50},{16,60},{32,80}};
    for(int i = 0; i < 5; i++) if(tab[i][0] == t) return tab[i][1];
    return 40;
}

/* ================================================================ musique
   musique_start : lance la musique en boucle si elle n'est pas deja en cours.
   musique_stop  : arrete la musique.
   On utilise a->voice pour savoir si un canal est actif.              */
void musique_start(Assets *a){
    if(!a->musique_menu) return;
    /* si deja en train de jouer, ne rien faire */
    if(a->voice >= 0 && voice_get_position(a->voice) >= 0) return;
    /* sinon (re)lancer */
    if(a->voice >= 0){ deallocate_voice(a->voice); a->voice = -1; }
    a->voice = play_sample(a->musique_menu, 220, 128, 1000, TRUE);
}

void musique_stop(Assets *a){
    if(!a->musique_menu) return;
    if(a->voice >= 0){
        voice_stop(a->voice);
        deallocate_voice(a->voice);
        a->voice = -1;
    } else {
        stop_sample(a->musique_menu); /* securite */
    }
}

/* ================================================================ highscores */
void charger_scores(int s[MAX_LEVELS]){
    for(int i = 0; i < MAX_LEVELS; i++) s[i] = 0;
    FILE *f = fopen("highscore.txt","r");
    if(f){ for(int i = 0; i < MAX_LEVELS; i++) fscanf(f,"%d",&s[i]); fclose(f); }
}

int charger_hs(int niv){ int s[MAX_LEVELS]; charger_scores(s); return s[niv-1]; }

void sauvegarder_hs(int niv, int score){
    int s[MAX_LEVELS]; charger_scores(s);
    if(score > s[niv-1]) s[niv-1] = score;
    FILE *f = fopen("highscore.txt","w");
    if(f){ for(int i = 0; i < MAX_LEVELS; i++) fprintf(f,"%d ",s[i]); fclose(f); }
}

/* ================================================================ texte big */
void grd_texte(BITMAP *dst, const char *txt, int cx, int cy, int sc, int col){
    int len = strlen(txt);
    int sx = cx - len*8*sc/2, sy = cy - 8*sc/2;
    int off[8][2] = {{-sc,0},{sc,0},{0,-sc},{0,sc},{-sc,-sc},{sc,-sc},{-sc,sc},{sc,sc}};
    for(int o = 0; o < 8; o++)
        for(int i = 0; i < len; i++)
            for(int py = 0; py < 8; py++) for(int px = 0; px < 8; px++)
                textprintf_ex(dst,font,sx+i*8*sc+px*sc+off[o][0],sy+py*sc+off[o][1],
                              makecol(0,0,0),-1,"%c",txt[i]);
    for(int i = 0; i < len; i++)
        for(int py = 0; py < 8; py++) for(int px = 0; px < 8; px++)
            textprintf_ex(dst,font,sx+i*8*sc+px*sc,sy+py*sc,col,-1,"%c",txt[i]);
}

/* ================================================================ splash
   MODIFIE : demarre la musique des la premiere image                   */
void afficher_splash(BITMAP *bg, Assets *a){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    while(keypressed()) readkey();

    /* --- musique demarre ici --- */
    musique_start(a);

    int t = 0;
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        if((t/30)%2 == 0)
            textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-40,
                                 makecol(255,220,0),-1,"Appuyez sur ENTREE pour jouer");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16); t++;
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ countdown */
void compte_a_rebours(BITMAP *buf, Assets *a){
    if(a->cd_attentifs){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_attentifs,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(2000);
    }
    if(a->cd_trois){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_trois,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(1000);
    }
    if(a->cd_deux){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_deux,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(1000);
    }
    if(a->cd_un){
        clear_bitmap(buf);
        stretch_sprite(buf,a->cd_un,0,0,SCREEN_W,SCREEN_H);
        blit(buf,screen,0,0,0,0,SCREEN_W,SCREEN_H); rest(2000);
    }
}

/* ================================================================ pseudo */
void saisir_pseudo(BITMAP *bg, char *pseudo, int maxlen){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    int len = 0; pseudo[0] = '\0';
    while(keypressed()) readkey();
    int pw=400, ph=180, px=(SCREEN_W-pw)/2, py=(SCREEN_H-ph)/2, blink=0;
    while(1){
        blink++;
        if(keypressed()){
            int k = readkey(); int asc = k&0xFF; int sc = (k>>8)&0xFF;
            if(sc == KEY_ENTER && len > 0) break;
            else if(sc == KEY_BACKSPACE && len > 0) pseudo[--len] = '\0';
            else if(asc >= 32 && asc < 127 && len < maxlen-1){ pseudo[len++]=(char)asc; pseudo[len]='\0'; }
        }
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        rectfill(buf, px, py, px+pw, py+ph, makecol(0,0,0));
        rect(buf,   px, py, px+pw, py+ph, makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+20, makecol(255,220,0),-1,"ENTREZ VOTRE PSEUDO");
        hline(buf, px+10, py+40, px+pw-10, makecol(255,220,0));
        char disp[64];
        snprintf(disp, sizeof(disp), (blink/30)%2==0 ? "%s_" : "%s ", pseudo);
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+80, makecol(255,255,255),-1,"%s",disp);
        textprintf_centre_ex(buf,font,SCREEN_W/2,py+140,makecol(180,180,180),-1,"ENTREE pour valider");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ victoire */
void afficher_victoire(BITMAP *buf, BITMAP *bg, BITMAP *win_bg, int score, const char *pseudo){
    int t = 0;
    while(!key[KEY_ENTER] && !key[KEY_ESC] && t < 600){
        clear_bitmap(buf);
        stretch_sprite(buf, win_bg ? win_bg : bg, 0, 0, SCREEN_W, SCREEN_H);
        srand(t*7+42);
        for(int i = 0; i < 40; i++){
            int sx = rand()%SCREEN_W, sy = (rand()%SCREEN_H + t*3)%SCREEN_H;
            int col;
            switch(i%4){
                case 0: col=makecol(255,220,0);  break;
                case 1: col=makecol(255,100,100);break;
                case 2: col=makecol(100,255,100);break;
                default:col=makecol(100,200,255);
            }
            circlefill(buf, sx, sy, 5, col);
        }
        if((t/20)%2 == 0)
            grd_texte(buf,"VICTOIRE !",SCREEN_W/2,SCREEN_H/2-60,4,makecol(255,220,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H/2+20,makecol(255,255,255),-1,"Bravo %s !",pseudo);
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H/2+45,makecol(255,220,0),-1,"Score final : %d",score);
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-40,  makecol(200,200,200),-1,"ENTREE pour revenir au menu");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16); t++;
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
}

/* ================================================================ gameover
   MODIFIE : arrete la musique a l'affichage, la relance au retour     */
void afficher_gameover(BITMAP *buf, BITMAP *go_bg, int score, int niv,
                   const char *pseudo, Assets *a){
    sauvegarder_hs(niv, score);

    /* --- stop musique --- */
    musique_stop(a);

    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(go_bg) stretch_sprite(buf,go_bg,0,0,SCREEN_W,SCREEN_H);
        else      clear_to_color(buf, makecol(20,0,0));
        int gy = SCREEN_H/2+80;
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy,    makecol(255,255,255),-1,"Dommage %s...",pseudo);
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy+20, makecol(255,255,255),-1,"Score : %d",score);
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy+40, makecol(255,220,0),-1,
                             "Meilleur score Niv %d : %d",niv,charger_hs(niv));
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-30,makecol(200,200,200),-1,"ENTREE = menu");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);

    /* --- reprend la musique pour le retour au menu --- */
    musique_start(a);
}

/* ================================================================ timeout
   MODIFIE : meme logique que gameover                                  */
void afficher_timeout(BITMAP *buf, BITMAP *go_bg, int score, int niv,
                  const char *pseudo, Assets *a){
    sauvegarder_hs(niv, score);

    /* --- stop musique --- */
    musique_stop(a);

    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(go_bg) stretch_sprite(buf,go_bg,0,0,SCREEN_W,SCREEN_H);
        else      clear_to_color(buf, makecol(20,0,0));
        int gy = SCREEN_H/2+60;
        grd_texte(buf,"TEMPS ECOULE !",SCREEN_W/2,SCREEN_H/2-40,3,makecol(255,80,0));
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy,    makecol(255,255,255),-1,"%s - Score : %d",pseudo,score);
        textprintf_centre_ex(buf,font,SCREEN_W/2,gy+20, makecol(255,220,0),-1,
                             "Meilleur score Niv %d : %d",niv,charger_hs(niv));
        textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-30,makecol(200,200,200),-1,"ENTREE = menu");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);

    /* --- reprend la musique pour le retour au menu --- */
    musique_start(a);
}

/* ================================================================ menu */
int menu(Assets *a){
    BITMAP *bg  = a->nuages_bg;
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);

    /* s'assurer que la musique tourne pendant le menu */
    musique_start(a);

    int choix = 0;
    const char *items[] = {
        "JOUER",
        "CHOISIR NIVEAU",
        "REGLES DU JEU",
        "HIGHSCORE",
        "QUITTER"
    };

    int nb_items = 5;
    int spacing = 52;
    int cx = SCREEN_W / 2;

    while(key[KEY_ENTER]) rest(10);

    while(!key[KEY_ESC]){
        clear_bitmap(buf);

        /* fond */
        if(bg) stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        else   clear_to_color(buf, makecol(0,0,120));

        /* calcul centrage vertical */
        int menu_height = nb_items * spacing;
        int start_y = (SCREEN_H - menu_height) / 2;

        /* affichage menu */
        for(int i = 0; i < nb_items; i++){
            int iy = start_y + i * spacing;

            if(choix == i)
                textprintf_centre_ex(buf, font, cx, iy,
                    makecol(255,255,0), -1, "> %s <", items[i]);
            else
                textprintf_centre_ex(buf, font, cx, iy,
                    makecol(255,220,0), -1, "%s", items[i]);
        }

        /* aide en bas */
        hline(buf, cx - 120, SCREEN_H - 45, cx + 120, makecol(200,170,0));
        textprintf_centre_ex(buf, font, cx, SCREEN_H - 30,
            makecol(200,170,0), -1, "HAUT / BAS   ENTREE");

        /* affichage */
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);

        /* contrôles */
        if(key[KEY_DOWN]){
            choix = (choix + 1) % nb_items;
            rest(180);
        }
        if(key[KEY_UP]){
            choix = (choix - 1 + nb_items) % nb_items;
            rest(180);
        }
        if(key[KEY_ENTER]){
            destroy_bitmap(buf);
            return choix;
        }

        rest(16);
    }

    destroy_bitmap(buf);
    return 4;
}

/* ================================================================ choisir niveau */
void choisir_niveau(BITMAP *bg, int *niv_out, int *score_out){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    int choix = 0;
    while(key[KEY_ENTER]) rest(10);
    int seuils[4] = {0, HS_NIV1, HS_NIV2, HS_NIV3};
    const char *labels[5] = {"NIVEAU 1","NIVEAU 2","NIVEAU 3","BOSS","RETOUR"};
    int cx = SCREEN_W/2;
    while(!key[KEY_ESC]){
        clear_bitmap(buf);
        if(bg) stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        else   clear_to_color(buf, makecol(0,0,120));
        for(int i = 0; i < 5; i++){
            int iy = 140 + i*60;
            if(choix == i)
                textprintf_centre_ex(buf,font,cx,iy,  makecol(255,255,0),-1,"> %s <",labels[i]);
            else
                textprintf_centre_ex(buf,font,cx,iy,  makecol(255,220,0),-1,"%s",labels[i]);
            if(i < 4){
                if(choix == i)
                    textprintf_centre_ex(buf,font,cx,iy+18,makecol(180,255,180),-1,"score depart: %d",seuils[i]);
                else
                    textprintf_centre_ex(buf,font,cx,iy+18,makecol(180,160,80),-1,"score depart: %d",seuils[i]);
            }
        }
        hline(buf, cx-120, SCREEN_H-45, cx+120, makecol(200,170,0));
        textprintf_centre_ex(buf,font,cx,SCREEN_H-30,makecol(200,170,0),-1,"HAUT / BAS   ENTREE");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        if(key[KEY_DOWN]){ choix=(choix+1)%5; rest(180); }
        if(key[KEY_UP])  { choix=(choix+4)%5; rest(180); }
        if(key[KEY_ENTER]){
            *niv_out   = (choix < 4) ? choix+1 : 0;
            *score_out = (choix < 4) ? seuils[choix] : 0;
            while(key[KEY_ENTER]) rest(10);
            destroy_bitmap(buf);
            return;
        }
        rest(16);
    }
    while(key[KEY_ESC]) rest(10);
    *niv_out = 0; *score_out = 0;
    destroy_bitmap(buf);
}

/* ================================================================ regles */
void afficher_regles(BITMAP *bg){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);

    while(key[KEY_ENTER]) rest(10);

    int cx = SCREEN_W / 2;

    const char *l[] = {
        "REGLES DU JEU","",
        "- Evite les bulles !",
        "- Tir auto toutes les 0.4s","",
        "Temps : Niv1=30s  Niv2=45s",
        "       Niv3=60s  Boss=75s","",
        "- Invincible au debut du niveau","",
        "- Boss : 30 HP",
        "BONUS (1 utilisation chacun) :",
        "  Q = Rafale rouge  (5s)",
        "  S = Invincible bleu ciel (5s)",
        "  D = Triple tir violet (5s)","",
        "Bonne chance !","","ENTREE pour revenir"
    };

    int nb = sizeof(l) / sizeof(l[0]);
    int spacing = 20;

    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);

        /* fond */
        if(bg) stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);
        else   clear_to_color(buf, makecol(0,0,120));

        /* centrage vertical */
        int total_height = nb * spacing;
        int start_y = (SCREEN_H - total_height) / 2;

        /* affichage */
        for(int i = 0; i < nb; i++){
            int iy = start_y + i * spacing;

            int col;
            if(i == 0)
                col = makecol(255,255,0); // titre
            else if(i == nb - 1)
                col = makecol(200,170,0); // retour
            else
                col = makecol(255,220,0);

            textprintf_centre_ex(buf, font, cx, iy, col, -1, "%s", l[i]);
        }

        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }

    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ highscores */
void afficher_highscores(BITMAP *hs_bg){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    int cx = SCREEN_W*3/4;
    const char *noms[4]   = {"Niveau 1","Niveau 2","Niveau 3","Boss"};
    int seuils[4]         = {HS_NIV1, HS_NIV2, HS_NIV3, HS_NIV4};
    while(!key[KEY_ENTER] && !key[KEY_ESC]){
        clear_bitmap(buf);
        if(hs_bg) stretch_sprite(buf,hs_bg,0,0,SCREEN_W,SCREEN_H);
        else      clear_to_color(buf, makecol(200,200,200));
        for(int i = 0; i < MAX_LEVELS; i++){
            int sc = charger_hs(i+1), iy = 150+i*65;
            textprintf_centre_ex(buf,font,cx,iy,   makecol(0,0,0),-1,"%s  (objectif: %d)",noms[i],seuils[i]);
            if(sc > 0)
                textprintf_centre_ex(buf,font,cx,iy+20,makecol(40,40,40),-1,"%d pts",sc);
            else
                textprintf_centre_ex(buf,font,cx,iy+20,makecol(100,100,100),-1,"- aucun -");
        }
        hline(buf, cx-120, SCREEN_H-45, cx+120, makecol(0,0,0));
        textprintf_centre_ex(buf,font,cx,SCREEN_H-30,makecol(0,0,0),-1,"ENTREE pour revenir");
        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }
    while(key[KEY_ENTER] || key[KEY_ESC]) rest(10);
    destroy_bitmap(buf);
}

/* ================================================================ bulles */
int compter_bulles(Bulle *b){
    int n = 0;
    for(int i = 0; i < MAX_BULLES; i++) if(b[i].active) n++;
    return n;
}

void apparition_bulles(Bulle *b, int niv){
    for(int i = 0; i < MAX_BULLES; i++) b[i].active = 0;
    if(niv == 4){
        int r = rayon_bulles(32);
        b[0] = (Bulle){rand()%(SCREEN_W-r*2)+r, rand()%150+50, (rand()%2?2:-2), VY_BOUNCE, 32, 1, BOSS_HP_MAX};
    } else {
        int tailles[3][2] = {{8,0},{8,4},{16,8}};
        int nb[3]         = {1,2,2};
        for(int i = 0; i < nb[niv-1]; i++){
            int t = tailles[niv-1][i], r = rayon_bulles(t);
            b[i] = (Bulle){rand()%(SCREEN_W-r*2)+r, rand()%150+50, (rand()%2?2:-2), VY_BOUNCE, t, 1, 1};
        }
    }
}

void separer_bulle(Bulle *b, int idx){
    int ns = b[idx].taille/2; if(ns < 2) return;
    int vx[2] = {-2, 2};
    for(int k=0, found=0; k<MAX_BULLES && found<2; k++)
        if(!b[k].active){ b[k]=(Bulle){b[idx].x,b[idx].y,vx[found],VY_BOUNCE,ns,1,1}; found++; }
}

/* ================================================================ boutons bonus */
void bonus_boutons(BITMAP *buf,
    int used_r, int used_b, int used_v,
    int active_r, int active_b, int active_v,
    int timer_r, int timer_b, int timer_v)
{
    int cy = SCREEN_H-35;
    int cxs[3] = {SCREEN_W-130, SCREEN_W-80, SCREEN_W-30};
    int cols[3];
    cols[0] = used_r ? makecol(80,80,80) : (active_r ? makecol(255,80,80)   : makecol(200,50,50));
    cols[1] = used_b ? makecol(80,80,80) : (active_b ? makecol(80,220,255)  : makecol(50,150,200));
    cols[2] = used_v ? makecol(80,80,80) : (active_v ? makecol(210,100,255) : makecol(150,80,200));
    const char *ltrs[3]  = {"Q","S","D"};
    int timers[3]  = {timer_r, timer_b, timer_v};
    int actives[3] = {active_r, active_b, active_v};
    for(int i = 0; i < 3; i++){
        circlefill(buf, cxs[i], cy, 22, cols[i]);
        circle(buf,     cxs[i], cy, 22, makecol(255,255,255));
        textprintf_centre_ex(buf,font,cxs[i],cy-3, makecol(255,255,255),-1,"%s",ltrs[i]);
        if(actives[i])
            textprintf_centre_ex(buf,font,cxs[i],cy+10,makecol(255,255,0),-1,"%ds",timers[i]/60+1);
    }
}

/* ================================================================ jeu niveau */
int jouer_niveau(Assets *a, int niv, int *score_total, const char *pseudo, int *bonus_used){
    BITMAP *buf = create_bitmap(SCREEN_W, SCREEN_H);
    BITMAP *bg  = a->bg[niv-1] ? a->bg[niv-1] : a->bg[0];

    int temps[4]    = {30, 45, 60, 75};
    int frames_left = temps[niv-1] * 60;

    const int HW = HOMER_W, HH = HOMER_H;
    int hx = SCREEN_W/2, hy = SCREEN_H - HH;
    int dir_homer = 0;

    Tir   tirs[MAX_TIRS];
    for(int i = 0; i < MAX_TIRS; i++) tirs[i].active = 0;

    Bulle bulles[MAX_BULLES];
    apparition_bulles(bulles, niv);

    int boss_hp    = (niv == 4) ? BOSS_HP_MAX : 0;
    int boss_shoot = 0;

    int gameover = 0, gagne = 0, timeout = 0;
    int immortal = 1, immortal_debut = 120;

    int active_r=0, active_b=0, active_v=0;
    int timer_r=0,  timer_b=0,  timer_v=0;

    int tir_compteur = 0;
    int score_niv    = 0;

    compte_a_rebours(buf, a);

    while(!key[KEY_ESC] && !gameover && !gagne && !timeout){

        if(--frames_left <= 0){ timeout = 1; continue; }

        /* deplacement */
        int moved = 0;
        if(key[KEY_LEFT]) { hx -= 8; dir_homer = -1; moved = 1; }
        if(key[KEY_RIGHT]){ hx += 8; dir_homer =  1; moved = 1; }
        if(!moved)          dir_homer = 0;
        if(hx < 0)          hx = 0;
        if(hx > SCREEN_W-HW) hx = SCREEN_W-HW;

        /* bonus */
        if(key[KEY_Q] && !bonus_used[0] && !active_r){ active_r=1; timer_r=DUR_BONUS; bonus_used[0]=1; }
        if(key[KEY_S] && !bonus_used[1] && !active_b){ active_b=1; timer_b=DUR_BONUS; bonus_used[1]=1; }
        if(key[KEY_D] && !bonus_used[2] && !active_v){ active_v=1; timer_v=DUR_BONUS; bonus_used[2]=1; }

        if(active_r){ timer_r--; if(timer_r <= 0) active_r=0; }
        if(active_b){ timer_b--; if(timer_b <= 0) active_b=0; }
        if(active_v){ timer_v--; if(timer_v <= 0) active_v=0; }

        if(immortal_debut > 0){ immortal_debut--; immortal=1; }
        else                  { immortal = active_b ? 1 : 0;  }

        /* tir automatique */
        int interval = active_r ? TIR_RAFALE : TIR_NORMAL;
        tir_compteur++;
        if(tir_compteur >= interval){
            tir_compteur = 0;
            typedef struct{ int vx,vy; } Dir;
            Dir dirs[3] = {{0,-10},{-7,-7},{7,-7}};
            int nb_dirs = active_v ? 3 : 1;
            int spawned = 0;
            for(int slot=0; slot<MAX_TIRS && spawned<nb_dirs; slot++){
                if(!tirs[slot].active){
                    tirs[slot].active = 1;
                    tirs[slot].x  = hx + HW/2;
                    tirs[slot].y  = hy;
                    tirs[slot].vx = dirs[spawned].vx;
                    tirs[slot].vy = dirs[spawned].vy;
                    spawned++;
                }
            }
        }

        /* mise a jour tirs */
        for(int i=0; i<MAX_TIRS; i++){
            if(!tirs[i].active) continue;
            tirs[i].x += tirs[i].vx;
            tirs[i].y += tirs[i].vy;
            if(tirs[i].y<0 || tirs[i].x<0 || tirs[i].x>SCREEN_W) tirs[i].active=0;
        }

        /* mise a jour bulles */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r = rayon_bulles(bulles[i].taille);
            bulles[i].vy += 1;
            bulles[i].x  += bulles[i].vx;
            bulles[i].y  += bulles[i].vy;
            if(bulles[i].y >= SCREEN_H-r*2){ bulles[i].y=SCREEN_H-r*2; bulles[i].vy=VY_BOUNCE; }
            if(bulles[i].y < 0)           { bulles[i].y=0;           bulles[i].vy=1;         }
            if(bulles[i].x < 0)           { bulles[i].x=0;           bulles[i].vx=-bulles[i].vx; }
            if(bulles[i].x > SCREEN_W-r*2) { bulles[i].x=SCREEN_W-r*2; bulles[i].vx=-bulles[i].vx; }
        }

        /* boss : boules de feu */
        if(niv == 4 && bulles[0].active){
            boss_shoot++;
            if(boss_shoot >= 60){
                boss_shoot = 0;
                int rb=rayon_bulles(32), spawned=0;
                for(int k=1; k<MAX_BULLES && spawned<2; k++){
                    if(!bulles[k].active){
                        bulles[k]=(Bulle){bulles[0].x+rb, bulles[0].y+rb,
                                          spawned==0?-3:3, 5, 2, 1, 1};
                        spawned++;
                    }
                }
            }
        }

        /* collisions tirs / bulles */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r = rayon_bulles(bulles[i].taille);
            for(int j=0; j<MAX_TIRS; j++){
                if(!tirs[j].active) continue;
                if(tirs[j].x > bulles[i].x && tirs[j].x < bulles[i].x+r*2 &&
                   tirs[j].y > bulles[i].y && tirs[j].y < bulles[i].y+r*2){
                    tirs[j].active = 0;
                    if(niv==4 && bulles[i].taille==32){
                        bulles[i].hp--; boss_hp=bulles[i].hp;
                        bulles[i].vy = VY_BOUNCE;
                        score_niv++; (*score_total)++;
                        if(bulles[i].hp <= 0) bulles[i].active=0;
                    } else {
                        score_niv++; (*score_total)++;
                        if(bulles[i].taille > 2 && niv != 4) separer_bulle(bulles,i);
                        bulles[i].active = 0;
                    }
                    break;
                }
            }
        }

        if(compter_bulles(bulles) == 0){ gagne=1; continue; }

        /* collision joueur / bulles */
        if(!immortal){
            for(int i=0; i<MAX_BULLES && !gameover; i++){
                if(!bulles[i].active) continue;
                int r = rayon_bulles(bulles[i].taille);
                if(hx+HW>bulles[i].x && hx<bulles[i].x+r*2 &&
                   hy+HH>bulles[i].y && hy<bulles[i].y+r*2) gameover=1;
            }
        }

        /* ===== RENDU ===== */
        clear_bitmap(buf);
        stretch_sprite(buf, bg, 0, 0, SCREEN_W, SCREEN_H);

        /* sprite Homer directionnel */
        BITMAP *homer_img;
        if(immortal){
            homer_img = a->homer_immortel;
        } else if(dir_homer > 0 && a->homer_droite){
            homer_img = a->homer_droite;
        } else if(dir_homer < 0 && a->homer_gauche){
            homer_img = a->homer_gauche;
        } else {
            homer_img = a->homer;
        }
        stretch_sprite(buf, homer_img, hx, hy, HW, HH);

        /* tirs */
        for(int i=0; i<MAX_TIRS; i++)
            if(tirs[i].active)
                stretch_sprite(buf, a->donut, tirs[i].x, tirs[i].y, 30, 30);

        /* bulles */
        for(int i=0; i<MAX_BULLES; i++){
            if(!bulles[i].active) continue;
            int r = rayon_bulles(bulles[i].taille), d = r*2;
            BITMAP *img = NULL;
            if(niv == 4){ img = (bulles[i].taille==32) ? a->boss_img : a->feu_img; }
            else         { img = a->bulle_img; }
            if(img)
                stretch_sprite(buf, img, bulles[i].x, bulles[i].y, d, d);
            else {
                int col = (niv==4 && bulles[i].taille==32) ? makecol(255,0,0) :
                          (niv==4) ? makecol(255,150,0) : makecol(0,150,255);
                circlefill(buf, bulles[i].x+r, bulles[i].y+r, r, col);
            }
        }

        /* HUD */
        textprintf_ex(buf,font,10,10,makecol(255,255,255),-1,"Score: %d",*score_total);
        textprintf_ex(buf,font,10,22,makecol(255,255,0),-1,"Niveau: %d/%d",niv,MAX_LEVELS);
        textprintf_ex(buf,font,10,34,makecol(200,200,200),-1,"Joueur: %s",pseudo);
        int secs = frames_left/60;
        textprintf_ex(buf,font,SCREEN_W-120,10,
                      (secs<=10)?makecol(255,50,50):makecol(100,255,100),-1,"Temps: %d",secs);

        /* barre boss */
        if(niv == 4){
            int bw=400, bh=20, bx=(SCREEN_W-bw)/2, by=10;
            int fw = (boss_hp*bw)/BOSS_HP_MAX;
            rectfill(buf, bx, by, bx+bw, by+bh, makecol(80,80,80));
            if(fw > 0) rectfill(buf, bx, by, bx+fw, by+bh, makecol(220,0,0));
            rect(buf, bx, by, bx+bw, by+bh, makecol(255,255,255));
            textprintf_centre_ex(buf,font,SCREEN_W/2,by+bh+6,makecol(255,50,50),-1,
                                 "BOSS HP : %d / %d",boss_hp,BOSS_HP_MAX);
        }

        /* invincible */
        if(immortal)
            textprintf_centre_ex(buf,font,SCREEN_W/2,SCREEN_H-60,
                                 makecol(100,255,255),-1,"*** VOUS ETES INVINCIBLE ! ***");

        /* boutons bonus */
        bonus_boutons(buf,
            bonus_used[0], bonus_used[1], bonus_used[2],
            active_r, active_b, active_v,
            timer_r, timer_b, timer_v);

        blit(buf, screen, 0, 0, 0, 0, SCREEN_W, SCREEN_H);
        rest(16);
    }

    /* ===== FIN DE NIVEAU ===== */
    int resultat;
    if(key[KEY_ESC]){
        resultat = -1;
    } else if(gagne){
        sauvegarder_hs(niv, score_niv);
        if(niv < MAX_LEVELS)
            resultat = 1;
        else {
            afficher_victoire(buf, bg, a->youwinn_bg, *score_total, pseudo);
            resultat = 2;
        }
    } else if(timeout){
        /* musique s'arrete dans show_timeout, reprend a la fin */
        afficher_timeout(buf, a->gameover_bg, score_niv, niv, pseudo, a);
        resultat = 0;
    } else {
        /* musique s'arrete dans show_gameover, reprend a la fin */
        afficher_gameover(buf, a->gameover_bg, score_niv, niv, pseudo, a);
        resultat = 0;
    }

    destroy_bitmap(buf);
    return resultat;
}