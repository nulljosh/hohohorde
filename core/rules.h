/* rules.h: the tables. Words are capitals because the letters are. */

struct kind { short hp, speed, dmg, r, worth, art, shadow; };
static const struct kind KIND[K_N] = {
    {8, 32, 5, 5, 1, S_flurry, S_shadow_s},        {18, 20, 8, 6, 1, S_snowling, S_shadow_m},
    {24, 38, 8, 5, 1, S_coal, S_shadow_s},         {32, 27, 10, 6, 2, S_ginger, S_shadow_s},
    {80, 17, 14, 8, 4, S_pudding, S_shadow_m},     {110, 21, 18, 8, 6, S_nutcracker, S_shadow_m},
    {620, 25, 24, 16, 30, S_drift, S_shadow_l},    {760, 23, 26, 17, 40, S_fruitcake, S_shadow_l},
    {860, 31, 26, 16, 50, S_wreath, S_shadow_l},   {5200, 27, 30, 15, 0, S_snuffer, S_shadow_xl},
};
static const char *const ELITE[3] = {"OLD DRIFT", "THE FRUITCAKE", "THE WREATH"};

struct item { const char *name, *what, *best, *how; short art; };
static const struct item ITEM[I_N] = {
    {"SNOWBALL", "THROWN AT THE NEAREST", "BLIZZARD", "FIVE AT A TIME, STRAIGHT THROUGH", S_icon_snowball},
    {"HOLLY", "SPINS ROUND YOU", "EVERGREEN", "A WHOLE HEDGE OF IT", S_icon_holly},
    {"HEARTH", "BURNS WHAT COMES CLOSE", "YULE LOG", "TWICE THE FIRE", S_icon_hearth},
    {"SPARKLER", "SPARKS EVERY WAY", "NEW YEAR'S EVE", "TWENTY FOUR AT ONCE", S_icon_sparkler},
    {"CANDY CANE", "GOES OUT AND COMES BACK", "PEPPERMINT TWIST", "THREE AT A TIME", S_icon_cane},
    {"CHESTNUTS", "ROAST, THEN BURST", "OPEN FIRE", "THE BURSTS ARE HUGE", S_icon_chestnut},
    {"HANDBELL", "RINGS THEM ALL BACK", "MIDNIGHT MASS", "STOPS THEM WHERE THEY STAND", S_icon_bell},
    {"WALKING STICK", "SWINGS WHERE YOU FACE", "LONG WALK HOME", "SWINGS ALL THE WAY ROUND", S_icon_staff},
    {"MITTENS", "WEAPONS 8% FASTER", "", "", S_icon_mittens},
    {"COCOA", "+20 HEALTH, HEALS SLOWLY", "", "", S_icon_cocoa},
    {"BOOTS", "WALK 8% FASTER", "", "", S_icon_boots},
    {"SCARF", "HITS HURT 8% LESS", "", "", S_icon_scarf},
    {"MISTLETOE", "LIGHT COMES FROM FURTHER", "", "", S_icon_mistletoe},
    {"TINSEL", "HIT 15% HARDER", "", "", S_icon_tinsel},
    {"BIG COAT", "WEAPONS REACH 10% WIDER", "", "", S_icon_coat},
    {"STOCKING", "15% MORE LIGHT", "", "", S_icon_stocking},
};

struct hero { const char *name, *line; short art; u8 weapon; short hp, speed; };
#define NHERO 5
static const struct hero HERO[NHERO] = {
    {"LAMPLIGHTER", "BEGINS WITH SNOWBALLS", S_lamplighter, I_SNOWBALL, 100, 100},
    {"WREN", "BEGINS WITH A WALKING STICK", S_wren, I_STAFF, 120, 97},
    {"RACCOON", "BEGINS WITH A SPARKLER", S_raccoon, I_SPARKLER, 85, 112},
    {"HOLLY WITCH", "BEGINS WITH HOLLY", S_witch, I_HOLLY, 95, 103},
    {"JACK", "BEGINS WITH CHESTNUTS", S_jack, I_CHESTNUT, 110, 98},
};

struct door { const char *name, *line, *a, *b; u8 ea, eb, folk; };
static const struct door DOOR[NHOUSE] = {
    {"THE BAKERY", "THE OVENS ARE LIT AGAIN.", "EAT: +20 HEALTH, AND FULL", "SHARE: MORE COCOA IN THE SNOW", E_FEAST, E_COCOA, 6},
    {"THE CLOCKMAKER", "EVERY CLOCK STARTS AT ONCE.", "A WATCH: WEAPONS 10% FASTER", "WIND THE LAMPS: WINDOWS FIRE FASTER", E_HASTE, E_LAMPS, 3},
    {"THE SALOON", "SOMEBODY FINDS THE PIANO.", "A STIFF ONE: HIT 12% HARDER", "A CHORUS: CAROLLERS SING LOUDER", E_MIGHT, E_PALS, 14},
    {"THE CHANDLER", "FORTY CANDLES, ALL FOR YOU.", "KEEP ONE: LIGHT FROM FURTHER", "GIVE THEM: WINDOWS REACH FURTHER", E_REACH, E_WARM, 4},
    {"THE CANNERY", "THE NIGHT SHIFT IS THAWING OUT.", "OILSKINS: HITS HURT 10% LESS", "A WHISTLE: CAROLLERS SING FASTER", E_GUARD, E_CHOIR, 18},
    {"THE SAWMILL", "THEY HAVE BEEN BURNING CHAIRS.", "AN AXE: HIT 12% HARDER", "PLANKS: SLEDS COME MORE OFTEN", E_MIGHT, E_SLEDS, 11},
    {"THE SCHOOLHOUSE", "THE CHILDREN KNOW ALL THE WORDS.", "A LESSON: ONE LEVEL, NOW", "A CHOIR: CAROLLERS SING FASTER", E_LEARN, E_CHOIR, 21},
    {"THE STABLE", "ONE HORSE. IT IS PLEASED.", "NEW SHOES: WALK 8% FASTER", "RUNNERS: SLEDS COME MORE OFTEN", E_SPEED, E_SLEDS, 2},
    {"THE PRINTER", "TOMORROW'S PAPER HAS YOU IN IT.", "READ IT: ONE LEVEL, NOW", "POST IT: CAROLLERS SING LOUDER", E_LEARN, E_PALS, 5},
    {"THE BLACKSMITH", "THE FORGE NEVER QUITE WENT OUT.", "STEEL TOES: HITS HURT 10% LESS", "SHUTTERS: HARDER TO SNUFF OUT", E_GUARD, E_SHUTTER, 4},
    {"THE LAMPLIGHTERS' HALL", "HIS COAT PEG IS STILL EMPTY.", "A SPARE LAMP: GET UP ONCE MORE", "NEW WICKS: WINDOWS FIRE FASTER", E_REVIVE, E_LAMPS, 9},
    {"WIDOW PINA'S", "SHE KEPT SOUP ON, JUST IN CASE.", "SOUP: +20 HEALTH, AND FULL", "THE POT: WINDOWS REACH FURTHER", E_FEAST, E_WARM, 1},
};
static const short PALS[NPAL] = {S_c_raccoon, S_c_penguin, S_c_duck, S_c_bear, S_c_cat, S_c_fox, S_c_frog, S_c_rabbit};
static const char *const PALNAME[NPAL] = {"RACCOON", "PENGUIN", "DUCK", "BEAR", "CAT", "FOX", "FROG", "RABBIT"};
static const char *const AVENUE[4] = {"CARRALL ST", "ABBOTT ST", "CAMBIE ST", "COLUMBIA ST"};
static const char *const ROAD[3] = {"WATER ST", "CORDOVA ST", "HASTINGS ST"};
static const short ROADY[3] = {170, 512, 853};
static const short HASTE[6] = {256, 236, 217, 199, 183, 169};   /* 0.92 to the n, of 256 */
