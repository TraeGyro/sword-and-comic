















































































































#ifndef NINJA_GAME_H
#define NINJA_GAME_H

#include <SDL.h>


#define STAGE_W       480          
#define STAGE_H       360          
#define SCREEN_W      960          
#define SCREEN_H      720          
#define STAGE_SCALE   2            
#define SPRITE_SCALE  4            
#define FPS           30           
#define FRAME_MS      (1000 / FPS)

#define GROUND_Y      (-106)       
#define MAX_HP        17           
#define HURT_INVULN   0.25f        
#define HURT_STUN     0.35f        
#define LAND_INVULN   0.4f         
#define HURT_FLASH_TIME 0.1f       
#define DMG_SHOW_TIME 0.6f         
#define ROUND_TIME    60.0f        
#define ROUND_OVERTIME 30.0f       
#define WEAPON_TIME   10.0f        
#define MAX_BULLETS   32           
#define MAX_SFX       8            


#define SEL_COUNT     6            





#define TITLE_FADE_TIME   2.0f     
#define TITLE_HINT_FADE   0.8f     
#define TITLE_ICON_W      388      
#define TITLE_ICON_H      340      
#define TITLE_ICON_CY     270.0f   
#define TITLE_MENU_Y      505.0f   
#define TITLE_MENU_DY     50.0f    




#define RULE_PAGE_MAX     5



#define CN_COUNT     255






#define CD_FX_FRAMES  94





#define CD_SFX_FRAME_3   1        
#define CD_SFX_FRAME_2   20       
#define CD_SFX_FRAME_1   39       
#define CD_SFX_FRAME_GO  57       
#define CD_FX_FPS     30
#define CD_FX_DUR     ((float)CD_FX_FRAMES / (float)CD_FX_FPS)   











#define SPAWN_FX_P1_FRAMES 76                  
#define SPAWN_FX_P2_FRAMES 91                  
#define SPAWN_FX_P1_SHOW   43                  
#define SPAWN_FX_P2_SHOW   56                  
#define SPAWN_FX_END       SPAWN_FX_P2_FRAMES  
#define SPAWN_FX_P2_SCALE  (150.0f / 168.0f)   


#define WPN_SWORD     1            
#define WPN_SPEAR     2            
#define WPN_AXE       3            
#define WPN_GUN       4            


#define ITEM_HP       1
#define ITEM_SPEAR    2
#define ITEM_AXE      3
#define ITEM_GUN      4
#define ITEM_KEY      5            
#define ITEM_POP_TIME 0.25f       
#define ITEM_HP_HEAL  2           
#define ITEM_DELAY_MIN  3         
#define ITEM_DELAY_SPAN 4         
#define KEY_DELAY       15.0f     

#define ITEM_HP_PCT     15
#define ITEM_GUN_PCT    35
#define ITEM_SPEAR_PCT  30
#define ITEM_AXE_PCT    20


#define HP_HEART_FRAMES 36        
#define HP_HEART_FPS    30
#define HP_HEART_DUR    ((float)HP_HEART_FRAMES / (float)HP_HEART_FPS)   
#define HP_HEART_SCALE  0.5f      



#define CHARM_FRAMES    72        
#define CHARM_FPS       30
#define CHARM_DUR       2.4f      




#define EXCLAIM_FRAMES  43        
#define EXCLAIM_FPS     30
#define EXCLAIM_DUR     ((float)EXCLAIM_FRAMES / (float)EXCLAIM_FPS)   



#define KEY_GLINT_FRAMES 60       
#define IRIS_FRAMES      67       




#define WIN_ICON_W       408      
#define WIN_ICON_H       360      








#define KO_SLOWMO_SCALE  0.25f   
#define KO_SLOWMO_REAL   1.5f    
#define KO_SLOWMO_TIME   (KO_SLOWMO_REAL * KO_SLOWMO_SCALE)  
#define IRIS_SWAP_FRAME  30       
#define KEY_GLINT_FPS    30
#define KEY_GLINT_DUR    ((float)KEY_GLINT_FRAMES / (float)KEY_GLINT_FPS)   
#define KEY_FX_SCALE     0.5f     
#define KEY_WIN_COUNT    3        





#define FTG_FLASH_FRAMES   31
#define FTG_FLASH_BASE_FPS 30
#define FTG_FLASH_SCALE    0.5f                                
#define FTG_FLASH_SPEED    1.5f                                
#define FTG_FLASH_PLAY_FPS ((float)(FTG_FLASH_BASE_FPS * FTG_FLASH_SPEED))  
#define FTG_FLASH_DUR      ((float)FTG_FLASH_FRAMES / FTG_FLASH_PLAY_FPS)   









#define FTG_GLOW_DIST   (STAGE_W / 5.0f)  
#define FTG_GLOW_TIME   3.0f              
#define FTG_SLASH_DMG   3                 
#define FTG_SLASH_SCALE 1.5f              
#define FTG_SLASH_FRAMES  12
#define FTG_SLASH_FPS     30
#define FTG_SLASH_DUR     ((float)FTG_SLASH_FRAMES / (float)FTG_SLASH_FPS)  











#define LXH_DIST      (STAGE_W / 4.0f)   
#define LXH_EDGE      231.0f             
#define LXH_CD        6.0f               
#define LXH_HIDE_TIME 0.1f               
#define LXH_FACE_TIME 0.2f               
#define LXH_FACE_OFF  20.0f              
#define LXH_FACE_DY   10.0f              
#define LXH_SLASH_DMG 1                  
#define LXH_SLASH_STUN 0.3f              
#define LXH_WPN_SWORD_PCT 35            
#define LXH_WPN_GUN_PCT   25            
#define LXH_WPN_SPEAR_PCT 25            
#define LXH_WPN_AXE_PCT   15            


#define LXH_SLASH_FRAMES  10
#define LXH_SLASH_FPS     30
#define LXH_SLASH_DUR     ((float)LXH_SLASH_FRAMES / (float)LXH_SLASH_FPS)   








#define TOBI_TIME        3.5f                                  
#define TOBI_CD          12.0f                                 
#define TOBI_GLITCH_FRAMES    72
#define TOBI_GLITCH_BASE_FPS  30
#define TOBI_CURSE_FRAMES     103
#define TOBI_CURSE_DUR    ((float)TOBI_CURSE_FRAMES / 30.0f)   
#define TOBI_GLITCH_FADE_IN  0.4f    
#define TOBI_GLITCH_FADE_OUT 0.3f    






#define DIO_TIME            4.0f      
#define DIO_CD             14.0f      
#define DIO_SLOW_FRAMES     72
#define DIO_SLOW_BASE_FPS   30
#define DIO_SLOW_FADE_IN    0.25f     
#define DIO_SLOW_FADE_OUT   0.4f      
#define DIO_REGEN           10.0f     








#define ELN_CHARGE_TIME     2.4f      
#define ELN_MARK_MAX        3         
#define ELN_MARK_SPEED      0.2f      
#define ELN_SEARCH_RANGE    (STAGE_W / 3.0f)  
#define ELN_FIST_DMG        5         
#define ELN_FIST_TIME       0.5f      
#define ELN_FIST_FALL_H     130.0f    
#define ELN_FIST_HIT_RANGE  20.0f     
#define ELN_RAGE_FRAMES     36        
#define ELN_RAGE_BASE_FPS   30
#define ELN_BOOM_FRAMES     217       
#define ELN_BOOM_BASE_FPS   30
#define ELN_BOOM_TIME       ((float)ELN_BOOM_FRAMES / (float)ELN_BOOM_BASE_FPS) 
#define ELN_BLUNT_FRAMES    28        
#define ELN_BLUNT_BASE_FPS  30
#define ELN_BLUNT_TIME      ((float)ELN_BLUNT_FRAMES / (float)ELN_BLUNT_BASE_FPS) 
#define ELN_BLUNT_FIST_DELAY 0.3f     









#define RDW_CD            8.0f      
#define RDW_ORB_TIME      10.0f     
#define RDW_ORB_DMG       2         
#define RDW_SLOW_PCT      0.2f      
#define RDW_SLOW_TIME     5.0f      
#define RDW_ORB_OFF       (STAGE_W / 6.0f)   
#define RDW_ORB_HIT_R     15.0f     
#define RDW_ORB_HIT_H     22.0f     
#define RDW_ORB_FLOAT     26.0f     
#define RDW_ORB_MAX       2         
#define RDW_ICE_TIME      5.0f      
#define RDW_ICE_DMG       2         
#define RDW_ICE_LEN       80.0f     
#define RDW_ICE_START     10.0f     
#define RDW_ICE_HIT_LEN   96.0f     
#define RDW_ICE_VISUAL_LEN 101.0f   
#define RDW_ICE_H         26.0f     
#define RDW_FROZEN_TIME   3.0f      
#define RDW_CAST_LOCK     2.0f      
#define RDW_RUNE_SCALE    0.35f     
#define RDW_ORB_FRAMES    90        
#define RDW_ICE_FRAMES    91        
#define RDW_ICE_HOLD_FRAME 34      
#define RDW_FROZEN_FRAMES 60        
#define RDW_RUNE_FRAMES   120       
#define RDW_FX_FPS        30        


enum {
    SFX_HIT = 0,      
    SFX_SHOOT,        
    SFX_JUMP,         
    SFX_PICK,         
    SFX_HURT,         
    SFX_ALERT,        
    SFX_COUNT,        
    SFX_GO,           
    SFX_WIN           
};




typedef struct {
    int   active;         
    int   owner;          
    float x, y;           
    float vx;             
    float hitT;           
} Bullet;


typedef struct {
    float x, y;
    int   type;           
    float delay;          
    float spawnT;         
    float animT;          
} Item;


typedef struct {
    int   active;         
    float x, y;           
    float t;              
} RdwOrb;


typedef struct {
    float x, y;           
    float vx, vy;         
    int   facing;         
    int   hp;
    int   weapon;         
    float weaponTime;     
    int   bodyFrame;      
    float bodyAnimT;      
    int   swingStep;      
    int   swingNew;       
    int   atkHit;         
    int   jumpLock;       
    int   airJumped;      
    int   wasJumpHeld;    

    
    int   hasFTG;         
    int   kunaiOn;        
    float kunaiX, kunaiY; 
    float ftgCd;          
    float flashT;         
    float flashX, flashY; 
    
    float glowT;          
    float ftgSlashT;      
    int   ftgSlashDir;    

    
    int   hasLXH;         
    float lxhCd;          
    float lxhT;           
    float lxhHideT;       
    int   lxhMid;         
    int   lxhDir;         
    float lxhFromX, lxhFromY; 
    float lxhToX, lxhToY;     

    
    int   hasTobi;        
    float tobiT;          
    float tobiCd;         
    float curseT;         

    



    int   hasDIO;         
    float dioCd;          
    float slowT;          
    float dioRegenT;      

    
    int   hasELN;         
    float elnChargeT;     
    int   elnMarks;       
    float elnBluntT;      
    float elnBluntX, elnBluntY; 
    float elnFistT;       
    float elnFistX, elnFistY; 
    int   elnFistHit;     
    float elnBoomT;       
    float elnBoomX, elnBoomY; 

    



    int   hasRDW;         
    float rdwCd;          
    float rdwCastT;       
    float rdwCastX, rdwCastY; 
    float rdwCastPY;      
    RdwOrb rdwOrbs[RDW_ORB_MAX]; 
    float rdwIceT;        
    float rdwIceX, rdwIceY; 
    int   rdwIceDir;      
    float rdwSlowT;       
    float frozenT;        
    float hurtT;          
    float stunT;          
    float landInvT;       
    int   knocked;        
    int   dmgShow;        
    float dmgShowT;       
    float lxhStunT;       
    float lxhSlashT;      
    int   lxhSlashDir;    
    float charmT;         
    float exclaimT;       
    int   keys;           
} Player;


typedef enum { GS_SELECT,     
               GS_READY,      
               GS_PLAYING,    
               GS_SLOWMO,     
               GS_GAMEOVER,   
               GS_SPAWN,      
               GS_TITLE,      
               GS_RULES }     
GameState;

typedef struct {
    Player  p1, p2;
    Bullet  bullets[MAX_BULLETS];
    Item    item;
    Item    key;          
    GameState state;
    float   overT;        
    int     overAdv;      
    int     irisFrame;    
    float   slowT;        
    float   keyWinT;      
    float   roundT;       
    int     winner;       
    int     winBy;        

    
    int   selCursor[2];    
    int   selChoice[2];    
    int   selConfirmed[2]; 
    float selNavT[2];      
    int   cdFrame;         
    int   spawnFrame;      

    
    float titleT;          
    int   titleCursor;     

    
    int   rulePage;        
} Game;


typedef struct {
    SDL_Texture *tex;
    int w, h;             
    int ax, ay;           
    int res;              
} Sprite;


typedef struct {
    Sprite body[4];       
    Sprite head;          
    Sprite weapon[4][4];  
    Sprite weaponMirror[4][4]; 
    Sprite bullet[2];     
    Sprite hpBar;         
    Sprite hpFill[MAX_HP + 1]; 
} PlayerGfx;

typedef struct {
    Sprite item[4];       
    Sprite hpHeart[HP_HEART_FRAMES]; 
    int    hpHeartN;      
    Sprite charmP1[CHARM_FRAMES]; 
    int    charmP1N;      
    Sprite charmP2[CHARM_FRAMES]; 
    int    charmP2N;      
    Sprite shadow;        
    Sprite flashBody[2];  
    Sprite flashHead[2];  
    Sprite digits[12];    
    Sprite letters[26];   
    Sprite cn[CN_COUNT];  
    Sprite kunai;         
    Sprite skillIcon;     
    Sprite ftgFlash[FTG_FLASH_FRAMES]; 
    int    ftgFlashN;     
    Sprite ftgGlow[4];    
    int    ftgGlowN;      
    Sprite ftgSlash[FTG_SLASH_FRAMES]; 
    int    ftgSlashN;     
    Sprite lxhIcon;       
    Sprite lxhFace;       
    Sprite lxhSlash[LXH_SLASH_FRAMES]; 
    int    lxhSlashN;     
    Sprite tobiIcon;      
    Sprite tobiGlitch[TOBI_GLITCH_FRAMES]; 
    int    tobiGlitchN;   
    Sprite tobiCurse[TOBI_CURSE_FRAMES];   
    int    tobiCurseN;    
    Sprite lockIcon;      
    Sprite dioIcon;       
    Sprite dioSlow[DIO_SLOW_FRAMES];      
    int    dioSlowN;      
    Sprite elnIcon;       
    Sprite elnMark;       
    Sprite elnFist;       
    Sprite elnRage[ELN_RAGE_FRAMES];      
    int    elnRageN;      
    Sprite elnBoom[ELN_BOOM_FRAMES];      
    int    elnBoomN;      
    Sprite elnBlunt[ELN_BLUNT_FRAMES];    
    int    elnBluntN;     
    Sprite rdwIcon;       
    Sprite rdwOrb[RDW_ORB_FRAMES];        
    int    rdwOrbN;       
    Sprite rdwIce[RDW_ICE_FRAMES];        
    int    rdwIceN;       
    Sprite rdwFrozen[RDW_FROZEN_FRAMES];  
    int    rdwFrozenN;    
    Sprite rdwRune[RDW_RUNE_FRAMES];      
    int    rdwRuneN;      
    Sprite selFace[SEL_COUNT];  
    Sprite countdownFx[CD_FX_FRAMES]; 
    int    countdownFxN;    
    Sprite spawnFxP1[SPAWN_FX_P1_FRAMES]; 
    int    spawnFxP1N;      
    Sprite spawnFxP2[SPAWN_FX_P2_FRAMES]; 
    int    spawnFxP2N;      
    Sprite keyGlint[KEY_GLINT_FRAMES]; 
    int    keyGlintN;       
    Sprite keyIcon;         
    Sprite exclaim[EXCLAIM_FRAMES]; 
    int    exclaimN;        
    Sprite winIcon;         
    Sprite titleIcon;       
    Sprite irisFx[IRIS_FRAMES]; 
    int    irisFxN;         
} GameGfx;


extern Game    g_game;
extern GameGfx g_gfx;
extern PlayerGfx g_pgfx[2];      
extern SDL_Renderer *g_renderer;
extern const Uint8 *g_keys;      



int  gfx_init(void);
void gfx_free(void);


int  audio_init(void);
void audio_free(void);
void audio_play(int sfxId, float pitch);   


void render_sprite(const Sprite *s, float cx, float cy, int flip, float scaleMul, Uint8 alpha);
void draw_text(const char *text, float cx, float cy, float px, SDL_Color color);
void draw_cn(const char *text, float cx, float cy, float px, SDL_Color color);   


Sprite *cn_sprite(const char *u3);   

#endif
