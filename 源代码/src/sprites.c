








#include "game.h"
#include <SDL_image.h>
#include <stdio.h>
#include <string.h>

static SDL_Color palWhite[128];

static void set_pal(SDL_Color *p, char ch, Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    p[(unsigned char)ch] = (SDL_Color){r, g, b, a};
}

static void init_palettes(void)
{
    
    set_pal(palWhite, 'w', 255, 255, 255, 255);
    set_pal(palWhite, 'y', 241, 196, 15, 255);
    set_pal(palWhite, 'x', 70, 70, 80, 255);
    set_pal(palWhite, 'r', 230, 60, 60, 255);
    set_pal(palWhite, 'g', 200, 200, 210, 255);
    set_pal(palWhite, 'd', 40, 30, 30, 255);
    set_pal(palWhite, 'k', 0, 0, 0, 120);
    

    set_pal(palWhite, '1', 255, 255, 255, 255);
    set_pal(palWhite, '0', 0, 0, 0, 0);
}


static Sprite make_tex(const char **rows, int w, int h, const SDL_Color *pal)
{
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    Uint32 *px = (Uint32 *)surf->pixels;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            char ch = rows[y][x];
            SDL_Color c = pal[(unsigned char)ch];
            Uint32 v = ((Uint32)c.a << 24) | ((Uint32)c.r << 16) | ((Uint32)c.g << 8) | (Uint32)c.b;
            px[y * w + x] = v;
        }
    }
    Sprite s;
    s.tex = SDL_CreateTextureFromSurface(g_renderer, surf);
    s.w = w;
    s.h = h;
    s.ax = w / 2;
    s.ay = h / 2;
    s.res = 2;            
    SDL_SetTextureBlendMode(s.tex, SDL_BLENDMODE_BLEND);
    SDL_FreeSurface(surf);
    return s;
}


static const char *body_stand[] = {   
".......####.......",
"......######......",
"......######......",
"......######......",
"......######......",
".....##o##o##.....",
".....oooooooo.....",
"....oooooooooo....",
"....oooooooooo....",
"....oooooooooo....",
".....oooooooo.....",
"......oooooo......",
".....########.....",
"....##########....",
"...##...##...##...",
"..####..##..####..",
"..##############..",
"..##############..",
"..##############..",
"..####..##..####..",
"...##...##...##...",
"...##...##...##...",
"...##...##...##...",
"...##...##...##...",
"....##..##..##....",
".....##.....##....",
};
static const char *body_walk[] = {    
".......####.......",
"......######......",
"......######......",
"......######......",
"......######......",
".....##o##o##.....",
".....oooooooo.....",
"....oooooooooo....",
"....oooooooooo....",
"....oooooooooo....",
".....oooooooo.....",
"......oooooo......",
".....########.....",
"....##########....",
"..##....##....##..",
".####...##...####.",
".###############..",
".##############...",
".##############...",
".####...##..####..",
"..##...##...##....",
"..##...##...##....",
"..##...##...##....",
"..##...##....##...",
"...##..##.....##..",
"....##.##.........",
};


static const char *head_rows[] = {
"..........##....",
".........####...",
"........##.##...",
".......##...##..",
".......#.....#..",
"......##....##..",
".....##......##.",
".....#........#.",
"....#.........#.",
"....#.........#.",
"...##........##.",
"..##..........##",
".##............#",
".#.............#",
"#...............",
"................",
};


static const char *sword[4][24] = {
{ 
"......##......",
"......##......",
".....w##w.....",
".....w##w.....",
"......ww......",
"......ww......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
".....yyyy.....",
"....x....x....",
"...##....##...",
"..###....###..",
},
{ 
"...........w..",
"..........ww..",
".........w##w.",
"........w##w..",
".......w##w...",
"......w##w....",
".....w##w.....",
"....w##w......",
"...w##w.......",
"...w##w.......",
"...ww.........",
"...##.........",
"...##.........",
"...##.........",
"...##.........",
"...##.........",
"...##.........",
"...##.........",
"...##.........",
"...##.........",
"..yyyy........",
".x....x.......",
"##....##......",
"##.....##.....",
},
{ 
"..............",
"..............",
"...wwwww......",
"..w##w..w.....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".w##w....w....",
".yyyy....y....",
"x....x..x.....",
"##....####....",
"..............",
},
{ 
"......##......",
"......##......",
"......ww......",
".....w##w.....",
".....w##w.....",
"......ww......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
"......##......",
".....yyyy.....",
"....x....x....",
"...##....##...",
"..###....###..",
},
};











static const char *shadow_rows[] = {
"......kkkkkkkkkk......",
"...kkkkkkkkkkkkkkkk...",
".kkkkkkkkkkkkkkkkkkkk.",
".kkkkkkkkkkkkkkkkkkkk.",
".kkkkkkkkkkkkkkkkkkkk.",
".kkkkkkkkkkkkkkkkkkkk.",
"...kkkkkkkkkkkkkkkk...",
"......kkkkkkkkkk......",
};


static const char *digit_rows[12][7] = {
{"11111","10001","10001","10001","10001","10001","11111"}, 
{"00100","01100","00100","00100","00100","00100","01110"}, 
{"11111","00001","00001","11111","10000","10000","11111"}, 
{"11111","00001","00001","11111","00001","00001","11111"}, 
{"10001","10001","10001","11111","00001","00001","00001"}, 
{"11111","10000","10000","11111","00001","00001","11111"}, 
{"11111","10000","10000","11111","10001","10001","11111"}, 
{"11111","00001","00001","00010","00100","00100","00100"}, 
{"11111","10001","10001","11111","10001","10001","11111"}, 
{"11111","10001","10001","11111","00001","00001","11111"}, 
{"00000","00000","00000","00000","00000","00110","00110"}, 
{"11001","11001","00010","00100","01000","10011","10011"}, 
};


static const char *letter_rows[26][7] = {
{"01110","10001","10001","11111","10001","10001","10001"}, 
{"11110","10001","10001","11110","10001","10001","11110"}, 
{"01111","10000","10000","10000","10000","10000","01111"}, 
{"11110","10001","10001","10001","10001","10001","11110"}, 
{"11111","10000","10000","11110","10000","10000","11111"}, 
{"11111","10000","10000","11110","10000","10000","10000"}, 
{"01111","10000","10000","10111","10001","10001","01111"}, 
{"10001","10001","10001","11111","10001","10001","10001"}, 
{"01110","00100","00100","00100","00100","00100","01110"}, 
{"00111","00010","00010","00010","00010","10010","01100"}, 
{"10001","10010","10100","11000","10100","10010","10001"}, 
{"10000","10000","10000","10000","10000","10000","11111"}, 
{"10001","11011","10101","10101","10001","10001","10001"}, 
{"10001","11001","10101","10011","10001","10001","10001"}, 
{"01110","10001","10001","10001","10001","10001","01110"}, 
{"11110","10001","10001","11110","10000","10000","10000"}, 
{"01110","10001","10001","10001","10101","10010","01101"}, 
{"11110","10001","10001","11110","10100","10010","10001"}, 
{"01111","10000","10000","01110","00001","00001","11110"}, 
{"11111","00100","00100","00100","00100","00100","00100"}, 
{"10001","10001","10001","10001","10001","10001","01110"}, 
{"10001","10001","10001","10001","10001","01010","00100"}, 
{"10001","10001","10001","10101","10101","10101","01010"}, 
{"10001","10001","01010","00100","01010","10001","10001"}, 
{"10001","10001","01010","00100","00100","00100","00100"}, 
{"11111","00001","00010","00100","01000","10000","11111"}, 
};


#include "cn_font.h"



static Sprite load_png(const char *path, int ax, int ay, int res)
{
    Sprite s = {NULL, 0, 0, ax, ay, res};
    SDL_Surface *surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("素材加载失败: %s (%s)", path, IMG_GetError());
        return s;
    }
    s.tex = SDL_CreateTextureFromSurface(g_renderer, surf);
    s.w = surf->w;
    s.h = surf->h;
    SDL_SetTextureBlendMode(s.tex, SDL_BLENDMODE_BLEND);
    SDL_FreeSurface(surf);
    return s;
}





static Sprite load_png_padded(const char *path, int ax, int ay, int res, int mirror)
{
    Sprite s = {NULL, 0, 0, ax, ay, res};
    SDL_Surface *surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("素材加载失败: %s (%s)", path, IMG_GetError());
        return s;
    }
    SDL_Surface *src = SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(surf);
    if (!src) return s;
    
    int mx = (ax > src->w - ax) ? ax : (src->w - ax);
    int my = (ay > src->h - ay) ? ay : (src->h - ay);
    int cw = 2 * mx + 4;
    int ch = 2 * my + 4;
    int cx = cw / 2, cy = ch / 2;                     
    int px = cx - ax, py = cy - ay;                   
    SDL_Surface *pad = SDL_CreateRGBSurfaceWithFormat(0, cw, ch, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!pad) { SDL_FreeSurface(src); return s; }
    SDL_FillRect(pad, NULL, 0);                       
    SDL_Rect r = {px, py, src->w, src->h};
    SDL_BlitSurface(src, NULL, pad, &r);
    if (mirror) {
        SDL_Surface *mir = SDL_CreateRGBSurfaceWithFormat(0, cw, ch, 32, SDL_PIXELFORMAT_ARGB8888);
        Uint32 *sp = (Uint32 *)pad->pixels, *dp = (Uint32 *)mir->pixels;
        for (int y = 0; y < ch; y++)
            for (int x = 0; x < cw; x++)
                dp[y * mir->pitch / 4 + x] = sp[y * pad->pitch / 4 + (cw - 1 - x)];
        SDL_FreeSurface(pad);
        pad = mir;
    }
    s.tex = SDL_CreateTextureFromSurface(g_renderer, pad);
    s.w = cw;
    s.h = ch;
    s.ax = cx;                                        
    s.ay = cy;
    SDL_SetTextureBlendMode(s.tex, SDL_BLENDMODE_BLEND);
    SDL_FreeSurface(src);
    SDL_FreeSurface(pad);
    return s;
}


int gfx_init(void)
{
    init_palettes();
    const char *names[2] = {"玩家1", "玩家2"};
    char path[256];
    for (int pi = 0; pi < 2; pi++) {
        
        for (int f = 0; f < 4; f++) {
            snprintf(path, sizeof(path), "assets/%s身体/%s身体%d.png", names[pi], names[pi], f + 1);
            g_pgfx[pi].body[f] = load_png(path, 10, 18, 2);
        }
        
        snprintf(path, sizeof(path), "assets/%s头部.png", names[pi]);
        g_pgfx[pi].head = load_png(path, 10, 28, 2);
        
        snprintf(path, sizeof(path), "assets/特效/受击闪白/闪白%s身体.png", names[pi]);
        g_gfx.flashBody[pi] = load_png(path, 10, 18, 2);
        snprintf(path, sizeof(path), "assets/特效/受击闪白/闪白%s头部.png", names[pi]);
        g_gfx.flashHead[pi] = load_png(path, 10, 28, 2);
        for (int w = 0; w < 4; w++) {
            if (w == 0) {
                
                static const int swordAx[4] = {-2, -2, -2, -2};
                static const int swordAy[4] = {32, 30, 26, 18};
                
                snprintf(path, sizeof(path), "assets/%s武器/%s武器剑1.png", names[pi], names[pi]);
                g_pgfx[pi].weapon[0][0] = load_png_padded(path, swordAx[0], swordAy[0], 2, 0);
                
                g_pgfx[pi].weaponMirror[0][0] = load_png_padded(path, swordAx[0], swordAy[0], 2, 1);
                for (int f = 1; f < 4; f++) {
                    snprintf(path, sizeof(path), "assets/%s武器/%s武器剑%d.png", names[pi], names[pi], f + 1);
                    g_pgfx[pi].weapon[0][f] = load_png(path, swordAx[f], swordAy[f], 2);
                }
                continue;
            }
            if (w == 2) {
                


                static const int axeAx[4] = {-4, -2, -2, -2};
                static const int axeAy[4] = {32, 28, 26, 22};
                for (int f = 0; f < 4; f++) {
                    snprintf(path, sizeof(path), "assets/%s斧头/斧-%d.png", names[pi], f + 1);
                    g_pgfx[pi].weapon[2][f] = load_png_padded(path, axeAx[f], axeAy[f], 2, 0);
                    g_pgfx[pi].weaponMirror[2][f] = load_png_padded(path, axeAx[f], axeAy[f], 2, 1);
                }
                continue;
            }
            if (w == 1) {
                




                static const int spearAx[4] = {8, 6, 4, 2};
                static const int spearAy[4] = {18, 18, 18, 18};
                for (int f = 0; f < 4; f++) {
                    snprintf(path, sizeof(path), "assets/%s矛/矛-%d.png", names[pi], f + 1);
                    g_pgfx[pi].weapon[1][f] = load_png_padded(path, spearAx[f], spearAy[f], 2, 0);
                }
                continue;
            }
            if (w == 3) {
                


                static const int gunAx[4] = {6, 7, 8, 10};
                static const int gunAy[4] = {18, 18, 18, 20};
                for (int f = 0; f < 4; f++) {
                    snprintf(path, sizeof(path), "assets/%s枪/枪-%d.png", names[pi], f + 1);
                    g_pgfx[pi].weapon[3][f] = load_png_padded(path, gunAx[f], gunAy[f], 2, 0);
                }
                continue;
            }
        }
        


        snprintf(path, sizeof(path), "assets/%s枪/子弹-1.png", names[pi]);
        g_pgfx[pi].bullet[0] = load_png_padded(path, -10, 20, 2, 0);
        snprintf(path, sizeof(path), "assets/%s枪/子弹-2.png", names[pi]);
        g_pgfx[pi].bullet[1] = load_png_padded(path, -8, 22, 2, 0);
        



        snprintf(path, sizeof(path), "assets/%s血条/血量.png", names[pi]);
        g_pgfx[pi].hpBar = load_png(path, 36, 11, 2);
        for (int f = 0; f < MAX_HP + 1; f++) {
            snprintf(path, sizeof(path), "assets/%s血条/%d.png", names[pi], f);
            g_pgfx[pi].hpFill[f] = load_png(path, 0, 0, 2);
        }
    }
    

    g_gfx.item[0] = load_png("assets/天降道具/血.png", 10, 8, 2);
    g_gfx.item[1] = load_png("assets/天降道具/矛.png", 3, 24, 2);
    g_gfx.item[2] = load_png("assets/天降道具/斧.png", 4, 16, 2);
    g_gfx.item[3] = load_png("assets/天降道具/枪.png", 12, 8, 2);
    



    g_gfx.hpHeartN = 0;
    for (int i = 0; i < HP_HEART_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/回血心heart/帧%02d.png", i + 1);
        g_gfx.hpHeart[i] = load_png(path, 28, 52, 2);
        if (!g_gfx.hpHeart[i].tex) break;
        g_gfx.hpHeartN = i + 1;
    }
    



    g_gfx.keyGlintN = 0;
    for (int i = 0; i < KEY_GLINT_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/钥匙keyglint/帧%02d.png", i + 1);
        g_gfx.keyGlint[i] = load_png(path, 36, 54, 2);
        if (!g_gfx.keyGlint[i].tex) break;
        g_gfx.keyGlintN = i + 1;
    }
    

    g_gfx.keyIcon = load_png("assets/钥匙记号.png", 13, 16, 4);
    



    g_gfx.exclaimN = 0;
    for (int i = 0; i < EXCLAIM_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/感叹号exclaim/帧%02d.png", i + 1);
        g_gfx.exclaim[i] = load_png(path, 42, 92, 2);
        if (!g_gfx.exclaim[i].tex) break;
        g_gfx.exclaimN = i + 1;
    }
    

    g_gfx.winIcon = load_png("assets/胜利图标.png", 51, 45, 1);
    


    g_gfx.titleIcon = load_png("assets/游戏图标.png", 590, 518, 1);
    


    g_gfx.irisFxN = 0;
    for (int i = 0; i < IRIS_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/转场iris/帧%03d.png", i + 1);
        g_gfx.irisFx[i] = load_png(path, 0, 0, 3);
        if (!g_gfx.irisFx[i].tex) break;
        g_gfx.irisFxN = i + 1;
    }
    



    g_gfx.charmP1N = 0;
    for (int i = 0; i < CHARM_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/魅惑charmedP1/帧%02d.png", i + 1);
        g_gfx.charmP1[i] = load_png(path, 30, 68, 2);
        if (!g_gfx.charmP1[i].tex) break;
        g_gfx.charmP1N = i + 1;
    }
    g_gfx.charmP2N = 0;
    for (int i = 0; i < CHARM_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/魅惑charmedP2/帧%02d.png", i + 1);
        g_gfx.charmP2[i] = load_png(path, 30, 68, 2);
        if (!g_gfx.charmP2[i].tex) break;
        g_gfx.charmP2N = i + 1;
    }
    g_gfx.shadow  = make_tex(shadow_rows, 22, 8, palWhite);
    for (int i = 0; i < 12; i++)   
        g_gfx.digits[i] = make_tex(digit_rows[i], 5, 7, palWhite);
    for (int i = 0; i < 26; i++)
        g_gfx.letters[i] = make_tex(letter_rows[i], 5, 7, palWhite);
    for (int i = 0; i < CN_COUNT; i++)
        g_gfx.cn[i] = make_tex(cn_rows[i], 16, 16, palWhite);
    
    g_gfx.kunai     = load_png("assets/波风水门/苦无.png", 16, 16, 2);
    g_gfx.skillIcon = load_png("assets/波风水门/技能图标.png", 20, 20, 2);
    



    g_gfx.lxhIcon = load_png("assets/罗小黑/技能图标.png", 40, 40, 4);
    g_gfx.lxhFace = load_png("assets/罗小黑/黑面.png", 21, 33, 4);
    


    g_gfx.lxhSlashN = 0;
    for (int i = 0; i < LXH_SLASH_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/罗小黑/特效/擦身斩sweep/帧%02d.png", i + 1);
        g_gfx.lxhSlash[i] = load_png(path, 104, 70, 2);
        if (!g_gfx.lxhSlash[i].tex) break;
        g_gfx.lxhSlashN = i + 1;
    }
    




    g_gfx.tobiIcon = load_png("assets/宇智波带土/技能图标.png", 40, 40, 4);
    g_gfx.tobiGlitchN = 0;
    for (int i = 0; i < TOBI_GLITCH_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/宇智波带土/特效/虚化glitch/帧%02d.png", i + 1);
        g_gfx.tobiGlitch[i] = load_png(path, 44, 54, 2);
        if (!g_gfx.tobiGlitch[i].tex) break;
        g_gfx.tobiGlitchN = i + 1;
    }
    g_gfx.tobiCurseN = 0;
    for (int i = 0; i < TOBI_CURSE_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/宇智波带土/特效/诅咒curse/帧%03d.png", i + 1);
        g_gfx.tobiCurse[i] = load_png(path, 56, 108, 2);
        if (!g_gfx.tobiCurse[i].tex) break;
        g_gfx.tobiCurseN = i + 1;
    }
    
    static const char *lock_rows[] = {
        "..yyyyy..",
        ".yy...yy.",
        "yy.....yy",
        "yy.....yy",
        ".yy...yy.",
        "..yyyyy..",
        "..yyyyy..",
        "..yyyyy..",
        "..yyxyy..",
        "..yyyyy..",
    };
    g_gfx.lockIcon = make_tex(lock_rows, 9, 10, palWhite);
    



    g_gfx.dioIcon = load_png("assets/迪奥/技能图标.png", 40, 40, 4);
    g_gfx.dioSlowN = 0;
    for (int i = 0; i < DIO_SLOW_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/迪奥/特效/时停slowed/帧%02d.png", i + 1);
        g_gfx.dioSlow[i] = load_png(path, 32, 68, 2);
        if (!g_gfx.dioSlow[i].tex) break;
        g_gfx.dioSlowN = i + 1;
    }
    






    g_gfx.elnIcon = load_png("assets/艾伦/技能图标.png", 40, 40, 4);
    g_gfx.elnMark = load_png("assets/艾伦/蓄力记号.png", 16, 22, 4);
    g_gfx.elnFist = load_png("assets/艾伦/巨人拳.png", 48, 60, 2);
    g_gfx.elnRageN = 0;
    for (int i = 0; i < ELN_RAGE_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/艾伦/特效/蓄力rage/帧%02d.png", i + 1);
        g_gfx.elnRage[i] = load_png(path, 40, 70, 2);
        if (!g_gfx.elnRage[i].tex) break;
        g_gfx.elnRageN = i + 1;
    }
    g_gfx.elnBoomN = 0;
    for (int i = 0; i < ELN_BOOM_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/艾伦/特效/巨人拳爆炸/帧%03d.png", i + 1);
        g_gfx.elnBoom[i] = load_png(path, 180, 262, 3);
        if (!g_gfx.elnBoom[i].tex) break;
        g_gfx.elnBoomN = i + 1;
    }
    

    g_gfx.elnBluntN = 0;
    for (int i = 0; i < ELN_BLUNT_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/艾伦/特效/蓄力预告blunt/帧%02d.png", i + 1);
        g_gfx.elnBlunt[i] = load_png(path, 64, 72, 2);
        if (!g_gfx.elnBlunt[i].tex) break;
        g_gfx.elnBluntN = i + 1;
    }
    









    g_gfx.rdwIcon = load_png("assets/鲁迪乌斯/技能图标.png", 40, 40, 4);
    g_gfx.rdwOrbN = 0;
    for (int i = 0; i < RDW_ORB_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/鲁迪乌斯/特效/水球orb/帧%02d.png", i + 1);
        g_gfx.rdwOrb[i] = load_png(path, 50, 100, 2);   
        if (!g_gfx.rdwOrb[i].tex) break;
        g_gfx.rdwOrbN = i + 1;
    }
    g_gfx.rdwIceN = 0;
    for (int i = 0; i < RDW_ICE_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/鲁迪乌斯/特效/冰刺spikes/帧%02d.png", i + 1);
        g_gfx.rdwIce[i] = load_png(path, 24, 96, 2);
        if (!g_gfx.rdwIce[i].tex) break;
        g_gfx.rdwIceN = i + 1;
    }
    g_gfx.rdwFrozenN = 0;
    for (int i = 0; i < RDW_FROZEN_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/鲁迪乌斯/特效/冻结frozen/帧%02d.png", i + 1);
        g_gfx.rdwFrozen[i] = load_png(path, 56, 74, 2);
        if (!g_gfx.rdwFrozen[i].tex) break;
        g_gfx.rdwFrozenN = i + 1;
    }
    g_gfx.rdwRuneN = 0;
    for (int i = 0; i < RDW_RUNE_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/鲁迪乌斯/特效/符文圈rune/帧%03d.png", i + 1);
        g_gfx.rdwRune[i] = load_png(path, 68, 62, 2);   
        if (!g_gfx.rdwRune[i].tex) break;
        g_gfx.rdwRuneN = i + 1;
    }
    



    g_gfx.ftgFlashN = 0;
    for (int i = 0; i < FTG_FLASH_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/波风水门/特效/瞬移parry/帧%02d.png", i + 1);
        g_gfx.ftgFlash[i] = load_png(path, 100, 96, 2);
        if (!g_gfx.ftgFlash[i].tex) break;
        g_gfx.ftgFlashN = i + 1;
    }
    


    g_gfx.ftgGlowN = 0;
    for (int i = 0; i < 4; i++) {
        snprintf(path, sizeof(path), "assets/波风水门/特效/发光轮廓/帧%d.png", i + 1);
        g_gfx.ftgGlow[i] = load_png(path, 12, 30, 2);
        if (!g_gfx.ftgGlow[i].tex) break;
        g_gfx.ftgGlowN = i + 1;
    }
    

    g_gfx.ftgSlashN = 0;
    for (int i = 0; i < FTG_SLASH_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/波风水门/特效/强化斩slash/帧%02d.png", i + 1);
        g_gfx.ftgSlash[i] = load_png(path, 44, 92, 2);
        if (!g_gfx.ftgSlash[i].tex) break;
        g_gfx.ftgSlashN = i + 1;
    }
    



    static const char *selFaceNames[SEL_COUNT] = {
        "minato", "xiaohei", "obito", "dio", "eren", "rudy"
    };
    for (int i = 0; i < SEL_COUNT; i++) {
        snprintf(path, sizeof(path), "assets/选人形象图/%s.png", selFaceNames[i]);
        g_gfx.selFace[i] = load_png(path, 256, 256, 1);
    }
    


    g_gfx.countdownFxN = 0;
    for (int i = 0; i < CD_FX_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/倒计时countdown/帧%03d.png", i + 1);
        g_gfx.countdownFx[i] = load_png(path, 76, 68, 2);
        if (!g_gfx.countdownFx[i].tex) break;
        g_gfx.countdownFxN = i + 1;
    }
    




    g_gfx.spawnFxP1N = 0;
    for (int i = 0; i < SPAWN_FX_P1_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/登场光柱respawn/帧%03d.png", i + 1);
        g_gfx.spawnFxP1[i] = load_png(path, 64, 136, 2);
        if (!g_gfx.spawnFxP1[i].tex) break;
        g_gfx.spawnFxP1N = i + 1;
    }
    g_gfx.spawnFxP2N = 0;
    for (int i = 0; i < SPAWN_FX_P2_FRAMES; i++) {
        snprintf(path, sizeof(path), "assets/特效/登场光束warpin/帧%03d.png", i + 1);
        g_gfx.spawnFxP2[i] = load_png(path, 96, 128, 2);
        if (!g_gfx.spawnFxP2[i].tex) break;
        g_gfx.spawnFxP2N = i + 1;
    }
    return 0;
}

void gfx_free(void)
{
    for (int pi = 0; pi < 2; pi++) {
        for (int i = 0; i < 4; i++) {
            if (g_pgfx[pi].body[i].tex)
                SDL_DestroyTexture(g_pgfx[pi].body[i].tex);
        }
        if (g_pgfx[pi].head.tex)
            SDL_DestroyTexture(g_pgfx[pi].head.tex);
        for (int w = 0; w < 4; w++) {
            for (int f = 0; f < 4; f++) {
                SDL_DestroyTexture(g_pgfx[pi].weapon[w][f].tex);
                SDL_DestroyTexture(g_pgfx[pi].weaponMirror[w][f].tex);   
            }
        }
        SDL_DestroyTexture(g_pgfx[pi].bullet[0].tex);
        SDL_DestroyTexture(g_pgfx[pi].bullet[1].tex);
        SDL_DestroyTexture(g_pgfx[pi].hpBar.tex);
        for (int f = 0; f < MAX_HP + 1; f++)
            SDL_DestroyTexture(g_pgfx[pi].hpFill[f].tex);
    }
    for (int i = 0; i < 4; i++)  SDL_DestroyTexture(g_gfx.item[i].tex);
    SDL_DestroyTexture(g_gfx.shadow.tex);
    SDL_DestroyTexture(g_gfx.flashBody[0].tex); 
    SDL_DestroyTexture(g_gfx.flashBody[1].tex);
    SDL_DestroyTexture(g_gfx.flashHead[0].tex);
    SDL_DestroyTexture(g_gfx.flashHead[1].tex);
    SDL_DestroyTexture(g_gfx.kunai.tex);       
    SDL_DestroyTexture(g_gfx.skillIcon.tex);   
    SDL_DestroyTexture(g_gfx.lxhIcon.tex);     
    SDL_DestroyTexture(g_gfx.lxhFace.tex);     
    for (int i = 0; i < LXH_SLASH_FRAMES; i++) SDL_DestroyTexture(g_gfx.lxhSlash[i].tex); 
    SDL_DestroyTexture(g_gfx.tobiIcon.tex);    
    for (int i = 0; i < TOBI_GLITCH_FRAMES; i++) SDL_DestroyTexture(g_gfx.tobiGlitch[i].tex); 
    for (int i = 0; i < TOBI_CURSE_FRAMES; i++)  SDL_DestroyTexture(g_gfx.tobiCurse[i].tex);  
    SDL_DestroyTexture(g_gfx.lockIcon.tex);     
    SDL_DestroyTexture(g_gfx.dioIcon.tex);     
    for (int i = 0; i < DIO_SLOW_FRAMES; i++)  SDL_DestroyTexture(g_gfx.dioSlow[i].tex);     
    SDL_DestroyTexture(g_gfx.elnIcon.tex);     
    SDL_DestroyTexture(g_gfx.elnMark.tex);     
    SDL_DestroyTexture(g_gfx.elnFist.tex);     
    for (int i = 0; i < ELN_RAGE_FRAMES; i++)  SDL_DestroyTexture(g_gfx.elnRage[i].tex);     
    for (int i = 0; i < ELN_BOOM_FRAMES; i++)  SDL_DestroyTexture(g_gfx.elnBoom[i].tex);     
    for (int i = 0; i < ELN_BLUNT_FRAMES; i++) SDL_DestroyTexture(g_gfx.elnBlunt[i].tex);    
    SDL_DestroyTexture(g_gfx.rdwIcon.tex);      
    for (int i = 0; i < RDW_ORB_FRAMES; i++)    SDL_DestroyTexture(g_gfx.rdwOrb[i].tex);    
    for (int i = 0; i < RDW_ICE_FRAMES; i++)    SDL_DestroyTexture(g_gfx.rdwIce[i].tex);    
    for (int i = 0; i < RDW_FROZEN_FRAMES; i++) SDL_DestroyTexture(g_gfx.rdwFrozen[i].tex); 
    for (int i = 0; i < RDW_RUNE_FRAMES; i++)   SDL_DestroyTexture(g_gfx.rdwRune[i].tex);   
    for (int i = 0; i < FTG_FLASH_FRAMES; i++) SDL_DestroyTexture(g_gfx.ftgFlash[i].tex); 
    for (int i = 0; i < 4; i++) SDL_DestroyTexture(g_gfx.ftgGlow[i].tex);                 
    for (int i = 0; i < FTG_SLASH_FRAMES; i++) SDL_DestroyTexture(g_gfx.ftgSlash[i].tex); 
    for (int i = 0; i < SEL_COUNT; i++)  SDL_DestroyTexture(g_gfx.selFace[i].tex);      
    for (int i = 0; i < CD_FX_FRAMES; i++) SDL_DestroyTexture(g_gfx.countdownFx[i].tex); 
    for (int i = 0; i < SPAWN_FX_P1_FRAMES; i++) SDL_DestroyTexture(g_gfx.spawnFxP1[i].tex); 
    for (int i = 0; i < SPAWN_FX_P2_FRAMES; i++) SDL_DestroyTexture(g_gfx.spawnFxP2[i].tex); 
    for (int i = 0; i < KEY_GLINT_FRAMES; i++) SDL_DestroyTexture(g_gfx.keyGlint[i].tex); 
    SDL_DestroyTexture(g_gfx.keyIcon.tex);  
    SDL_DestroyTexture(g_gfx.winIcon.tex);  
    SDL_DestroyTexture(g_gfx.titleIcon.tex);  
    for (int i = 0; i < IRIS_FRAMES; i++) SDL_DestroyTexture(g_gfx.irisFx[i].tex); 
    for (int i = 0; i < 12; i++) SDL_DestroyTexture(g_gfx.digits[i].tex);
    for (int i = 0; i < 26; i++) SDL_DestroyTexture(g_gfx.letters[i].tex);
    for (int i = 0; i < CN_COUNT; i++) SDL_DestroyTexture(g_gfx.cn[i].tex);
}


Sprite *cn_sprite(const char *u3)
{
    for (int i = 0; i < CN_COUNT; i++)
        if (!strncmp(cn_chars[i], u3, 3))
            return &g_gfx.cn[i];
    return NULL;
}
