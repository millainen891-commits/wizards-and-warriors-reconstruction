#include <windows.h>
#include <stddef.h>
#include <io.h>
#include <fcntl.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <dplay.h>
#include "soundfx.h"
#include "spoke.h"
#include "screen.h"
#include "atmos.h"
#include "audioc.h"
#include "binkvid.h"
#include "bmp16.h"
#include "bsp.h"
#include "bspcache.h"
#include "cardctrl.h"
#include "cdprot.h"
#include "collide.h"
#include "compass.h"
#include "config.h"
#include "d3dtimer.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "dialog.h"
#include "dpcon.h"
#include "efx.h"
#include "efxcache.h"
#include "globals.h"
#include "guild.h"
#include "jentry.h"
#include "jhp_part.h"
#include "jhpmap.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "mpconn.h"
#include "mpoly.h"
#include "msgreq.h"
#include "mshadow.h"
#include "netcon.h"
#include "newclip.h"
#include "particle.h"
#include "pccreate.h"
#include "pcmodel.h"
#include "pcmounts.h"
#include "pcorders.h"
#include "pctalk.h"
#include "playsam.h"
#include "propefx.h"
#include "rpal.h"
#include "runtime.h"
#include "scenload.h"
#include "segwrite.h"
#include "shopball.h"
#include "soundefx.h"
#include "spelleff.h"
#include "spells.h"
#include "sr_game.h"
#include "texlist.h"
#include "textmsg.h"
#include "towndojo.h"
#include "townhall.h"
#include "townhub.h"
#include "townmage.h"
#include "townpawn.h"
#include "townsmit.h"
#include "towntmpl.h"
#include "towntvrn.h"
#include "townyard.h"
#include "traps.h"
#include "treasure.h"
#include "vector.h"
#include "warp.h"
#include "wclock.h"
#include "winmain.h"
#include "trig.h"
#include "texture.h"
#include "graphobj.h"
#include "deep6.h"

Camera iCamera;
Bmp16 *gMainSpellBall[SPELLBALL_NUMOF];

extern HWND gHWnd;

InventoryIcon icondata[246] = {
	{ "i_lsword", 1, 4 },
	{ "i_katan3", 1, 4 },
	{ "i_ssworp", 1, 3 },
	{ "i_katan2", 1, 3 },
	{ "i_batax2", 1, 3 },
	{ "i_mace2", 1, 3 },
	{ "i_hammr2", 1, 3 },
	{ "i_mace1", 1, 3 },
	{ "i_bastrd", 1, 5 },
	{ "i_2hand", 1, 5 },
	{ "i_katan4", 1, 5 },
	{ "i_mavin", 1, 4 },
	{ "i_longax", 1, 6 },
	{ "i_pikewp", 1, 6 },
	{ "i_lance", 1, 6 },
	{ "i_dagger", 1, 2 },
	{ "i_throw", 2, 1 },
	{ "i_dart", 2, 1 },
	{ "i_star", 2, 1 },
	{ "i_stave", 1, 6 },
	{ "i_lngbow", 2, 3 },
	{ "i_shbow", 2, 3 },
	{ "i_sling", 2, 1 },
	{ "i_arow1", 2, 1 },
	{ "i_cbbolt", 2, 1 },
	{ "i_bullet", 1, 1 },
	{ "i_bucklr", 2, 2 },
	{ "i_smshld", 2, 2 },
	{ "i_mdshld", 2, 2 },
	{ "i_lgshld", 2, 3 },
	{ "i_wdshld", 2, 2 },
	{ "i_cvshld", 2, 3 },
	{ "i_rod01", 1, 2 },
	{ "i_wand01", 1, 2 },
	{ "i_potn01", 1, 1 },
	{ "i_potn02", 1, 1 },
	{ "i_potn03", 1, 1 },
	{ "i_amul01", 1, 1 },
	{ "i_amul02", 1, 1 },
	{ "i_scroll", 1, 1 },
	{ "i_powd01", 1, 1 },
	{ "i_powd02", 1, 1 },
	{ "i_powd03", 1, 1 },
	{ "i_bomb", 1, 1 },
	{ "i_ring", 1, 1 },
	{ "i_braclt", 1, 1 },
	{ "i_necklc", 1, 1 },
	{ "i_torch", 1, 2 },
	{ "i_torch2", 1, 2 },
	{ "i_lantrn", 1, 1 },
	{ "i_key01", 1, 1 },
	{ "i_key02", 1, 1 },
	{ "i_key03", 1, 1 },
	{ "i_crsbow", 2, 2 },
	{ "i_chnbts", 2, 2 },
	{ "i_chnglv", 1, 2 },
	{ "i_chnhlm", 1, 1 },
	{ "i_chnleg", 2, 2 },
	{ "i_chntop", 2, 3 },
	{ "i_dbtbts", 2, 2 },
	{ "i_dbtleg", 2, 2 },
	{ "i_dbttop", 2, 3 },
	{ "i_karleg", 2, 2 },
	{ "i_kartop", 2, 3 },
	{ "i_lthbts", 2, 2 },
	{ "i_lthleg", 2, 2 },
	{ "i_lthtop", 2, 3 },
	{ "i_lthglv", 1, 2 },
	{ "i_nnbbts", 2, 2 },
	{ "i_nnbhlm", 1, 1 },
	{ "i_nnbleg", 2, 2 },
	{ "i_nnbtop", 2, 3 },
	{ "i_nnrbts", 2, 2 },
	{ "i_nnrhlm", 1, 1 },
	{ "i_nnrleg", 2, 2 },
	{ "i_nnrtop", 2, 3 },
	{ "i_pltbts", 2, 2 },
	{ "i_pltglv", 1, 2 },
	{ "i_pltleg", 2, 2 },
	{ "i_plttop", 2, 3 },
	{ "i_pstrob", 2, 4 },
	{ "i_katan1", 1, 2 },
	{ "i_swdrap", 1, 4 },
	{ "i_barhlm", 1, 1 },
	{ "i_conhlm", 1, 1 },
	{ "i_fulhlm", 1, 1 },
	{ "i_grthlm", 1, 1 },
	{ "i_salhlm", 1, 1 },
	{ "i_plnrob", 2, 4 },
	{ "i_magrob", 2, 4 },
	{ "i_rod02", 1, 2 },
	{ "i_wand02", 1, 2 },
	{ "i_wand03", 1, 2 },
	{ "i_staf01", 1, 6 },
	{ "i_staf02", 1, 6 },
	{ "i_book01", 1, 1 },
	{ "i_book02", 1, 1 },
	{ "i_openpk", 2, 2 },
	{ "i_basich", 2, 2 },
	{ "i_dblax", 2, 3 },
	{ "i_genie", 1, 1 },
	{ "i_gldsck", 1, 1 },
	{ "i_gndlfh", 1, 1 },
	{ "i_axeogr", 2, 2 },
	{ "i_skull", 1, 1 },
	{ "i_jewelk", 1, 1 },
	{ "i_kerahs", 1, 5 },
	{ "i_koolie", 1, 1 },
	{ "i_lizskl", 1, 1 },
	{ "i_magich", 2, 2 },
	{ "i_priest", 1, 1 },
	{ "i_ratskl", 1, 1 },
	{ "i_robinh", 1, 1 },
	{ "i_samrih", 1, 1 },
	{ "i_sdeath", 1, 6 },
	{ "i_shellh", 1, 1 },
	{ "i_shellp", 2, 3 },
	{ "i_shovel", 1, 4 },
	{ "i_trtlsh", 2, 2 },
	{ "i_tridnt", 1, 6 },
	{ "i_lhrhlm", 1, 1 },
	{ "i_lktgld", 1, 1 },
	{ "i_wlfbne", 1, 1 },
	{ "i_ssword", 1, 3 },
	{ "i_box", 1, 1 },
	{ "i_openbx", 1, 1 },
	{ "i_pouch", 1, 1 },
	{ "i_openpo", 1, 1 },
	{ "i_bnbag1", 1, 1 },
	{ "i_bnbag2", 1, 1 },
	{ "i_wndskt", 1, 2 },
	{ "i_barbra", 2, 1 },
	{ "i_token", 1, 1 },
	{ "i_incnse", 1, 1 },
	{ "i_potmty", 1, 1 },
	{ "i_potblu", 1, 1 },
	{ "i_potred", 1, 1 },
	{ "i_potyel", 1, 1 },
	{ "i_cpoker", 1, 3 },
	{ "i_hpoker", 1, 3 },
	{ "i_monkey", 1, 1 },
	{ "i_csnake", 1, 1 },
	{ "i_spdreg", 1, 1 },
	{ "i_helmsk", 1, 1 },
	{ "i_sledge", 1, 4 },
	{ "i_pckaxe", 2, 3 },
	{ "i_metblb", 1, 1 },
	{ "i_cyngem", 1, 1 },
	{ "i_grngem", 1, 1 },
	{ "i_prpgem", 1, 1 },
	{ "i_redgem", 1, 1 },
	{ "i_vltgem", 1, 1 },
	{ "i_ylwgem", 1, 1 },
	{ "i_keymin", 1, 1 },
	{ "i_trylvr", 1, 3 },
	{ "i_evleye", 1, 1 },
	{ "i_ogrcsk", 1, 1 },
	{ "i_wddowl", 1, 2 },
	{ "i_ivybnd", 1, 1 },
	{ "i_jwlbnd", 1, 1 },
	{ "i_bigjwl", 1, 1 },
	{ "i_drgpc1", 1, 2 },
	{ "i_drgpc2", 1, 2 },
	{ "i_drgpc3", 1, 2 },
	{ "i_hndcrk", 1, 1 },
	{ "i_elbrim", 1, 1 },
	{ "i_elskcn", 1, 1 },
	{ "i_blkidl", 1, 1 },
	{ "i_mkypaw", 1, 1 },
	{ "i_tusk", 1, 1 },
	{ "i_throck", 1, 1 },
	{ "i_keyshr", 1, 1 },
	{ "i_ringva", 1, 1 },
	{ "i_ankh", 1, 1 },
	{ "i_keylch", 1, 1 },
	{ "i_sunkey", 1, 1 },
	{ "i_anakey", 1, 1 },
	{ "i_glyph1", 1, 2 },
	{ "i_glyph2", 2, 2 },
	{ "i_glyph3", 2, 2 },
	{ "i_angel1", 1, 1 },
	{ "i_angel2", 1, 1 },
	{ "i_anaurn", 1, 1 },
	{ "i_lghtob", 1, 2 },
	{ "i_push", 2, 1 },
	{ "i_lyhart", 1, 1 },
	{ "i_pierat", 1, 1 },
	{ "i_keyher", 1, 1 },
	{ "i_lokpih", 1, 1 },
	{ "i_necalg", 1, 1 },
	{ "i_scrol3", 1, 1 },
	{ "i_hide", 2, 2 },
	{ "i_arow2", 2, 1 },
	{ "i_arow3", 2, 1 },
	{ "i_arow4", 2, 1 },
	{ "i_axmagi", 2, 2 },
	{ "i_barbts", 2, 2 },
	{ "i_sprmag", 1, 6 },
	{ "i_batax3", 2, 1 },
	{ "i_hammer", 2, 2 },
	{ "i_book05", 1, 1 },
	{ "i_bowmag", 2, 3 },
	{ "i_club", 1, 3 },
	{ "i_dagmag", 1, 2 },
	{ "i_dart2", 2, 1 },
	{ "i_gauche", 1, 2 },
	{ "i_karbts", 2, 2 },
	{ "i_katan5", 1, 4 },
	{ "i_lsworm", 1, 4 },
	{ "i_batax", 2, 2 },
	{ "i_macema", 1, 3 },
	{ "i_maghm2", 2, 2 },
	{ "i_plthlm", 1, 1 },
	{ "i_potgre", 1, 1 },
	{ "i_potorg", 1, 1 },
	{ "i_potpur", 1, 1 },
	{ "i_sambts", 2, 2 },
	{ "i_samglv", 1, 2 },
	{ "i_samleg", 2, 2 },
	{ "i_samtop", 2, 3 },
	{ "i_samrob", 2, 4 },
	{ "i_shroud", 2, 2 },
	{ "i_swdbrd", 1, 4 },
	{ "i_swdflc", 1, 3 },
	{ "i_swdflm", 1, 5 },
	{ "i_rapegg", 1, 1 },
	{ "i_trseed", 1, 1 },
	{ "i_hatelf", 1, 1 },
	{ "i_hatinv", 1, 1 },
	{ "I_bbband", 1, 1 },
	{ "I_bigorn", 1, 1 },
	{ "I_bigred", 1, 1 },
	{ "I_grnbnd", 1, 1 },
	{ "I_ingot", 1, 1 },
	{ "I_hook", 1, 1 },
	{ "I_amul03", 1, 1 },
	{ "I_amul04", 1, 1 },
	{ "I_amul05", 1, 1 },
	{ "I_amul06", 1, 1 },
	{ "I_bracbr", 1, 1 },
	{ "I_bracebl", 1, 1 },
	{ "I_bracst", 1, 1 },
	{ "I_flute", 1, 2 },
	{ "I_lute", 2, 3 },
	{ "I_lyre", 2, 2 },
	{ "I_pipes", 1, 1 }
};

char *dragiconname[38] = {
	"I_anablk",
	"I_anaobl",
	"I_anasta",
	"I_anatal",
	"I_anawid",
	"I_barbrk",
	"I_barl1",
	"I_barl2",
	"I_bucket",
	"I_chest",
	"I_chrcrb",
	"I_chrcry",
	"I_chregy",
	"I_chror1",
	"I_chror2",
	"I_chrwod",
	"I_chsteg",
	"I_chstpi",
	"I_coffin",
	"I_cratbr",
	"I_cratdw",
	"I_crate",
	"I_craten",
	"I_crateo",
	"I_cratet",
	"I_drblok",
	"I_foodca",
	"I_logrud",
	"I_ogrbar",
	"I_pot1",
	"I_sarcop",
	"I_swheel",
	"I_urnanb",
	"I_urnans",
	"I_urnceb",
	"I_urnces",
	"I_vasmar",
	"I_vaswhi"
};

int gGarethFlag = 0;
int gInitGarethFlag = 0;
unsigned long gGMUniqueBits = 0;
char *serialIDtag = "SER#DWW082600DWB";
int gMovieEscape = 0;
int gMovieNum = 0;
int gFadeInFlag = 0;

char *pathStr[10] = {
	"INSTALL",
	"CD-ROM",
	"NARRATOR",
	"SPEECH",
	"MUSIC",
	"MODEL-MONSTER",
	"MODEL-PROP",
	"MODEL-ITEM",
	"MODEL-REFPAL",
	"MOVIE"
};

static Bmp16 * gCreditBack = 0;

int creditx[3] = { 25, 225, 425 };

#define NUM_MOVIES (4)

#define LOBUTT_QUIT (0)
#define LOBUTT_CREDITS (1)
#define LOBUTT_INTRO (2)
#define LOBUTT_START (3)

char *moviename[NUM_MOVIES] = {
	"intro.bik",
	"book.bik",
	"book.bik",
	"book.bik"
};

Point textLipPos[4] = {
	{ 216, 386 },
	{ 370, 386 },
	{ 216, 434 },
	{ 379, 436 }
};

void Random_Seed(unsigned long);
int Random(int);
Bitmap *gSpellMask;
Bmp16 *gDeadPortrait[DEADPORTRAIT_NUMOF];
Bmp16 *gSpecOpBall[SPECOPBALL_NUMOF][NUM_BALLSTATES];
Bmp16 *gSpellMPage;

extern int gProcButtons;
extern int gDragBox, gDragY;

Bmp16 *gParchTurn[NUM_BUTTSTATES];
int Levelmap_ResetMasks(void);

Bmp16 *gTownArrow[2][2];

extern LPDIRECTPLAY4A gDP;
extern void DoneLPCPortrait(void), DonePCPortrait(void);
extern Bmp16 *gPicButt[2];

Bitmap *gSpellFizzle[3];
Bitmap *gSpellGreyMask;
Bitmap *gManaStencil;
Bmp16 *gDirArrow;
Bmp16 *gSkillBox;
Bmp16 *gOpBall[OPBALL_NUMOF][NUM_BALLSTATES];
Bmp16 *gSpellGrey;
Bmp16 *gMainSpellOverlay;
extern void InitPCPortrait(void), InitLPCPortrait(void);
extern void fpu_mask_exceptions(void);

void GMData_Write(void)
{
	FILE *fp = fopen("gminfo.dat", "wb");

	if (fp) {
		fwrite(&gPartyWarshipFlag, 4, 1, fp);
		fwrite(&gGMUniqueBits, 4, 1, fp);
		fclose(fp);
	}
}

void GMData_Read(void)
{
	FILE *fp;

	gPartyWarshipFlag = 0;
	gGMUniqueBits = 0;
	fp = fopen("gminfo.dat", "rb");
	if (!fp) {
		GMData_Write();
		return;
	}
	fread(&gPartyWarshipFlag, 4, 1, fp);
	fread(&gGMUniqueBits, 4, 1, fp);
	fclose(fp);
}

void DeltaVec(vec4_t out, const vec3_t from, const vec3_t to)
{
	VectorSubtract(to, from, out);
	out[3] = sqrt(Vec3_DotProduct(out, out));
}

void D6_AdjustBase(Terrain *world, vec3_t position, float offset)
{
	vec3_t origin;

	VectorCopy(position, origin);
	position[1] = -327670.0f;
	collide_seg2world(world, origin, position, 0, 1, 768.0f);
	position[1] += offset;
}

Bmp16 *gSpellManaBall[6];
Bmp16 *gSpellButton[6];
Bmp16 *gArrowButt[2][2];
Bmp16 *gSpellMPageBall[6];
Bmp16 *gItemBoxIcon[ITEMBOX_NUMOF][NUM_BUTTSTATES];
Bmp16 *gSpellHiName[6];
Bitmap *gShopBoxIcon[8][2];

void DragLPC(int player, int slot)
{
	int dy, held, i;

	gDragFlag = 1;
	dy = slot * 80 - gMousepos.y;
	gDragY = gMousepos.y + dy;
	gDragBox = slot;
	held = GetMouseButton(MOUSEBUTT_LEFT);
	while (held) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT))
			gDragY = gMousepos.y + dy;
		if (gDragY < 0)
			gDragY = 0;
		else if (gDragY >= 400)
			gDragY = 400;
		gDragBox = (int)((gDragY + 40.0) * 0.0125);
		if (gDragBox < 0)
			gDragBox = 0;
		else if (gDragBox >= MAX_PC)
			gDragBox = MAX_PC - 1;
		gNewInfoReady = 1;
		LPCStatusUpdate(player, 0);
		held = GetMouseButton(MOUSEBUTT_LEFT);
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	if (gDragBox >= gLocalN)
		gDragBox = gLocalN - 1;
	if (slot < gDragBox) {
		for (i = slot; i < gDragBox; i++)
			gLocalI[i] = gLocalI[i + 1];
		gLocalI[gDragBox] = player;
	} else if (slot > gDragBox) {
		for (i = slot; i > gDragBox; i--)
			gLocalI[i] = gLocalI[i - 1];
		gLocalI[gDragBox] = player;
	}
	gDragFlag = 0;
	gNewInfoReady = 1;
	nMouseFields = 0;
	LPCStatusUpdate(player, 0);
	nMouseFields = 0;
	ClearMouseButtons();
}

void SetFileNum(const char *src, char *dst, int number)
{
	int i;
	char digit;

	strcpy(dst, src);
	for (i = 0; dst[i] != '.'; i++) {
		if (!dst[i] || i >= 12)
			break;
	}
	i--;
	while (i >= 0) {
		digit = number % 10;
		dst[i] = digit + '0';
		number /= 10;
		i--;
		if (!number)
			break;
	}
}

void LoadFonts(void)
{
	int i;

	FontPalNDX = 0;
	for (i = 0; i < NUM_FONTS; i++) {
		FontPAL[i] = NULL;
		gFontRemapColor[i] = -1;
	}
	gFont[0] = Font_Load("D6FNT01.FNT");
	gFont[1] = Font_Load("D6FNT03.FNT");
	gFont[2] = Font_Load("D6FNT54.FNT");
	gFont[3] = Font_Load("D6FNT40.FNT");
	gFont[4] = Font_Load("D6FNT49.FNT");
	gFont[5] = Font_Load("D6FNT42.FNT");
	Font_LoadPal16(5, "D6FNT42.P16");
	gFont[6] = Font_Load("D6FNT58.FNT");
	Font_LoadPal16(6, "D6FNT58.P16");
	gFont[7] = Font_Load("D6FNT50.FNT");
	Font_LoadPal16(7, "D6FNT50.P16");
	gFont[8] = Font_Load("D6FNT47.FNT");
	Font_LoadPal16(8, "D6FNT47.P16");
	gFont[9] = Font_Load("D6FNT56.FNT");
	Font_LoadPal16(9, "D6FNT56.P16");
	gFont[10] = Font_Load("D6FNT48.FNT");
	Font_LoadPal16(10, "D6FNT48.P16");
	gFont[11] = Font_Load("D6FNT53.FNT");
	Font_LoadPal16(11, "D6FNT53.P16");
	gFont[FONT_DIALOG] = Font_Load("D6FNT57.FNT");
	Font_LoadPal16(FONT_DIALOG, "D6FNT57.P16");
	Font_CreateDialogColorPals(FONT_DIALOG);
	SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
	gFont[FONT_SCRIBE] = Font_Load("D6FNT52.FNT");
	Font_LoadPal16(FONT_SCRIBE, "D6FNT52.P16");
	Font_CreateDialogColorPals(FONT_SCRIBE);
	SetDialogFontColor(FONT_SCRIBE, DIALOGCOLOR_TAN);
	gFont[14] = Font_Load("D6FNT43.FNT");
	Font_LoadPal16(14, "D6FNT43.P16");
	gFont[15] = Font_Load("D6FNT26.FNT");
	Font_LoadPal16(15, "D6FNT26.P16");
	gFont[16] = Font_Load("D6FNT14.FNT");
	Font_LoadPal16(16, "D6FNT14.P16");
	fontCanvas = gCanvas;
}

void LoadItemIcons(void)
{
	int i;
	char name[256];

	gNumItemIcons = 246;
	for (i = 0; i < gNumItemIcons; i++) {
		sprintf(name, "itemicon/%s.bmp", icondata[i].name);
		gItemIcon[i] = Bmp16_MaskLoadFromBMP(name, BMP_COLORKEY);
	}
	gNumDragIcons = 38;
	for (i = 0; i < gNumDragIcons; i++) {
		sprintf(name, "dragicon/%s.bmp", dragiconname[i]);
		gDragIcon[i] = Bmp16_MaskLoadFromBMP(name, BMP_COLORKEY);
	}
}

void FreeItemIcons(void)
{
	int i;

	for (i = 0; i < gNumItemIcons; i++)
		Bitmap_Free(gItemIcon[i]);
	for (i = 0; i < gNumDragIcons; i++)
		Bitmap_Free(gDragIcon[i]);
}

void LoadItems(void)
{
	char name[80];
	int file, i;

	strcpy(name, "D6ITEM.DAT");
	file = open(name, O_RDONLY | O_BINARY);
	if (file == -1) {
		sprintf(zStr, "DEEP6: ERROR! Can't Open %s", name);
		D6Err(zStr);
	}
	lseek(file, 0, SEEK_SET);
	read(file, &gNumItems, sizeof(gNumItems));
	if (gNumItems >= MAX_ITEMS) {
		sprintf(zStr, "DEEP6: ERROR! MAX_ITEMS Exceeded (%d Items in file)", gNumItems);
		D6Err(zStr);
	}
	memset(Item, 0, sizeof(ItemRec));
	for (i = 1; i <= gNumItems; i++) {
		lseek(file, i * sizeof(ItemRec), SEEK_SET);
		read(file, Item + i, sizeof(ItemRec));
	}
	close(file);
}

int VecAngleDif(int a, int b)
{
	int diff = (a & ANGLE_MASK) - (b & ANGLE_MASK);

	if (diff > ANGLE_180)
		diff -= ANGLE_360;
	else if (diff < -ANGLE_180)
		diff += ANGLE_360;
	return diff;
}

int VecAngle(int x1, int y1, int x2, int y2)
{
	double dy, dx;

	dx = x2 - x1;
	dy = y2 - y1;
	if (dx == 0 && dy == 0)
		return 0;
	return (ANGLE_360 - (int)(atan2(dy, dx) * 10430.37835047045) / 64 + ANGLE_90) & ANGLE_MASK;
}

int VecVAngle(const vec3_t from, const vec3_t to)
{
	double dx, dy, dz;
	double distance;
	int angle;

	dx = to[0] - from[0];
	dz = to[2] - from[2];
	dy = to[1] - from[1];
	if (dx == 0 && dz == 0)
		return dy > 0.0 ? -256 : 256;
	distance = sqrt(dx * dx + dz * dz);
	angle = (int)(atan2(distance, dy) * 10430.37835047045) / 64;
	return (ANGLE_360 - angle + ANGLE_90) & ANGLE_MASK;
}

int VecDistance(float x1, float y1, float x2, float y2)
{
	double dx = x2 - x1;
	double dy = y2 - y1;

	dx *= dx;
	dy *= dy;
	return sqrt(dx + dy);
}

void VecBaseToDestDirMat(const vec3_t from, const vec3_t to, vec3_t rows[3])
{
	vec3_t forward, up, side;

	VectorSubtract(to, from, forward);
	VectorNormalize(forward);
	side[0] = -forward[2];
	side[1] = 0;
	side[2] = forward[0];
	CrossProduct(forward, side, up);
	VectorNormalize(up);
	VectorCopy(side, rows[0]);
	VectorCopy(up, rows[1]);
	VectorCopy(forward, rows[2]);
}

void WaitForReturn(void)
{
	int running = Card_GetTimerState();

	if (running)
		Card_SetTimerThread(CARDTIMER_STOP);
	while (GetAsyncKeyState(VK_RETURN)) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	while (!GetAsyncKeyState(VK_RETURN)) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	while (GetAsyncKeyState(VK_RETURN)) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	if (running)
		Card_SetTimerThread(CARDTIMER_START);
	CheckW95Msg();
	ClearKeyStates();
	ClearMouseButtons();
	hotkeyMODE = HOTKEY_NONE;
}

void InitRandom(void)
{
	Random_Seed(MMClockTicks());
}

int DiceRoll(Dice dice)
{
	int total = dice.bonus;

	if (dice.count > 0)
		while (--dice.count != -1)
			total += 1 + Random(dice.sides);
	return total;
}

int MsgDelay(int factor)
{
	int delay = factor * gMsgDelay / 100;

	return delay < 100 ? 100 : delay;
}

void InitPlayers(void)
{
	int i;

	gGamePLoc = PLOC_TOWN;
	for (i = 0; i < MAX_PLAYERS; i++) {
		gPlayerIds[i] = 0;
		gPlayerLoc[i] = PLOC_TOWN;
		gPlayerWaitFlag[i] = 0;
		gPlayerPCAop[i] = 0;
		SegHoldStatus[i] = SEGHOLD_NONE;
	}
	gLocalPlayer = 1;
	gPlayerIds[0] = 1;
}

void LoadPaths(void)
{
	FILE *file;
	int i, j, found;

	for (i = 0; i < NUM_PATHS; i++)
		gFilePath[i][0] = 0;
	file = fopen("SSPATH.DAT", "rt");
	if (!file) {
		strcpy(gFilePath[PATH_INSTALL], "");
		strcpy(gFilePath[PATH_CDROM], "G:");
		strcpy(gFilePath[PATH_SPEECH], "G:/D6KEYDISK/SPEECH");
		strcpy(gFilePath[PATH_MOVIE], "G:/D6KEYDISK/MOVIE");
		strcpy(gFilePath[PATH_MUSIC], "G:/D6KEYDISK/MUSIC");
		strcpy(gFilePath[PATH_NARRATOR], "SPEECH");
		file = fopen("SSPATH.DAT", "wt");
		if (!file) {
			D6Debug("DEEP6: Can't Create D6PATH.DAT!", 1);
			return;
		}
		for (i = 0; i < NUM_PATHS; i++)
			if (gFilePath[i][0])
				fprintf(file, "%s %s\n", pathStr[i], gFilePath[i]);
		fclose(file);
	} else {
		while (fgets(zStr, MAX_PATHNAME, file)) {
			found = 0;
			for (i = 0; i < NUM_PATHS && !found; i++) {
				if (!strnicmp(pathStr[i], zStr, strlen(pathStr[i]))) {
					j = strlen(pathStr[i]);
					while (j < MAX_PATHNAME && zStr[j] && zStr[j] == ' ')
						j++;
					strcpy(gFilePath[i], zStr + j);
					j = strlen(gFilePath[i]);
					while (j > 0 && (gFilePath[i][j-1] == '\r' || gFilePath[i][j-1] == '\n'))
						gFilePath[i][--j] = 0;
					found = 1;
				}
			}
		}
		fclose(file);
	}
	for (i = 0; i < NUM_PATHS; i++) {
		j = strlen(gFilePath[i]);
		if (j > 0 && gFilePath[i][j-1] != '\\' && gFilePath[i][j-1] != '/') {
			gFilePath[i][j] = '/';
			gFilePath[i][j+1] = 0;
		}
		for (j = 0; gFilePath[i][j]; j++)
			if (gFilePath[i][j] == '\\')
				gFilePath[i][j] = '/';
	}
	if (!gFilePath[PATH_SPEECH][0]) {
		if (gFilePath[PATH_CDROM]) {
			strcpy(gFilePath[PATH_SPEECH], gFilePath[PATH_CDROM]);
			strcat(gFilePath[PATH_SPEECH], "D6KEYDISK/SPEECH/");
		} else
			strcpy(gFilePath[PATH_SPEECH], "SPEECH/");
	}
	if (!gFilePath[PATH_NARRATOR][0])
		strcpy(gFilePath[PATH_NARRATOR], "SPEECH/");
	if (!gFilePath[PATH_MOVIE][0]) {
		if (gFilePath[PATH_CDROM]) {
			strcpy(gFilePath[PATH_MOVIE], gFilePath[PATH_CDROM]);
			strcat(gFilePath[PATH_MOVIE], "D6KEYDISK/MOVIE/");
		} else
			strcpy(gFilePath[PATH_MOVIE], "MOVIE/");
	}
	if (!gFilePath[PATH_MUSIC][0]) {
		if (gFilePath[PATH_CDROM]) {
			strcpy(gFilePath[PATH_MUSIC], gFilePath[PATH_CDROM]);
			strcat(gFilePath[PATH_MUSIC], "D6KEYDISK/MUSIC/");
		} else
			strcpy(gFilePath[PATH_MUSIC], "MUSIC/");
	}
}

int InitStuff(void)
{
	int i, n;
	char name[80];
	vec3_t position;
	Size size;
	Point origin, at;

	s_numwpolys = 0;
	s_NumTWater = 0;
	gMusicFlag = 0;
	SB_Tag.field = 0;
	gGarethFlag = 0;
	gInitGarethFlag = 0;
	gPartyWarshipFlag = 0;
	gGMUniqueBits = 0;
	SetDialogWindow(DIALOGSIZE_SMALL);
	LoadPaths();
	nMouseFields = 0;
	strcpy(gSaveName, "D6GAME.SAV");
	InitOps();
	ClearOps();
	UserPhaseClock = MAX_PHASECLOCK;
	UserPhaseMult = 1000000.0f;
	gPCDeleteFlag = 0;
	gPCRamping = 0;
	gMonstersRamping = 0;
	gRetainMonsterRamping = 0;
	gAutoJumpClock = 0;
	gTextMsgOpenFlag = 0;
	gPCMModelInUse = 0;
	hotkeyMODE = HOTKEY_NONE;
	gCreaturesN = 6;
	gPCStatusFlag = 0;
	for (i = 0; i < MAX_PC; i++) {
		gPCLatchProp[i] = 0;
		PCFollow[i] = 0;
		InitPCTalk(i);
	}
	memset(gPortalFlag, 0, sizeof(gPortalFlag));
	memset(gPortalBase, 0, sizeof(gPortalBase));
	memset(gPortalHRet, 0, sizeof(gPortalHRet));
	memset(gPortalHome, 0, sizeof(gPortalHome));
	Texlist_Init();
	InitJournal();
	InitSFXQueue();
	gMouseLeftOnLook = 2;
	gScribeFlag = 0;
	scribeheight = 4;
	netconEnable = 0;
	netconInhibit = 0;
	netconFlag = 0;
	netconIdx = 0;
	netconW = 220;
	netconH = 140;
	netconX = 320;
	netconY = 0;
	for (i = 0; i < NUM_NETCONLINES; i++)
		netconText[i][0] = 0;
	gUnderwater = 0;
	gTownNumber = TOWN_VALEIA;
	gSpokeNumber = SPOKE_OUTDOOR0;
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	gMoveArrowFlag = 1;
	gMoveArrowY = 0;
	gDebugFlag = 0;
	TACSelect = -1;
	gMsgDelay = 40;
	gUPDTime = 0;
	gNetUPDMonTime = 0;
	gUPDFreq = 50;
	gNetUPDMonFreq = 62;
	gWorldViewSize = 0;
	gWorldViewStatus = 0;
	gWorldView_x = WORLDVIEW_X;
	gWorldView_y = WORLDVIEW_Y;
	gWorldView_w = WORLDVIEW_WIDTH;
	gWorldView_h = WORLDVIEW_HEIGHT;
	numActiveNpc = 0;
	gDP = NULL;
	gNewInfoReady = 0;
	gConPC = 0;
	gClient = 0;
	gServer = 0;
	gMultiPlayer = 0;
	gController = 0;
	controllerIDidx = 0;
	gWaitNetController = 0;
	gWaitConFlag = 0;
	InitModels();
	Model_InitPolyGlobals();
	gCamera = &iCamera;
	EFX_Camera = &iCamera;
	size.width = gWorldView_w;
	size.height = gWorldView_h;
	origin.x = WORLDVIEW_X;
	origin.y = WORLDVIEW_Y;
	position[0] = 0.0f;
	position[1] = 0.0f;
	position[2] = 0.0f;
	Camera_InitZBuf(gCamera, gCanvas, position, size, origin);
	gTerrainZBufAdr = (u16 *)gCamera->depth->surface;
	LoadFonts();
	LoadStrings();
	InitMessageQueue();
	LoadPointers();
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	Card_SetTimerThread(CARDTIMER_START);
	InitRandom();
	InitHelmData();
	RPal__Init();
	LoadTreasureLists("D6TRLIST.DAT");
	gMenuBack = NULL;
	gLeatherBack = NULL;
	CheckW95Msg();
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	gMenuBack = Bmp16_LoadFromBMP("LOGO.BMP");
	at.x = 0;
	at.y = 0;
	D6_Bitmap_Draw16(gMenuBack, gCanvas, at);
	Screen_Update();
	gMainLeft = Bmp16_LoadFromBMP("MAIN5DL.BMP");
	gMainBott = Bmp16_LoadFromBMP("MAIN5DB.BMP");
	gMainRost = Bmp16_LoadFromBMP("MAIN5DR.BMP");
	gMainTTop = Bmp16_LoadFromBMP("MAIN5DT.BMP");
	gMainSpellOverlay = Bmp16_LoadFromBMP("MAIN4DSM.BMP");
	gMainSpellBall[0] = Bmp16_LoadFromBMP("M4DBALLY.BMP");
	gMainSpellBall[1] = Bmp16_LoadFromBMP("M4DBALLB.BMP");
	gMainSpellBall[2] = Bmp16_LoadFromBMP("M4DBALLR.BMP");
	for (n = 0; n < ITEMBOX_NUMOF; n++) {
		SetFileNum("IBOXU00.BMP", name, n);
		gItemBoxIcon[n][BUTT_UP] = Bmp16_LoadFromBMP(name);
		SetFileNum("IBOXD00.BMP", name, n);
		gItemBoxIcon[n][BUTT_DOWN] = Bmp16_LoadFromBMP(name);
	}
	gDirArrow = Bmp16_MaskLoadFromBMP("DIRARROW.BMP", BMP_COLORKEY);
	for (n = 0; n < PCNEXTBUTT_NUMOF; n++) {
		SetFileNum("PCNEXT00.BMP", name, n);
		gPCNextButt[n] = Bmp16_LoadFromBMP(name);
	}
	for (n = 0; n < SCROLLBUTT_NUMOF; n++) {
		SetFileNum("SCROLL00.BMP", name, n);
		gScrollButt[n] = Bmp16_LoadFromBMP(name);
	}

	gSpecOpBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICBREATU.BMP", BMP_COLORKEY);
	gSpecOpBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICBREATO.BMP", BMP_COLORKEY);
	gSpecOpBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICBREATD.BMP", BMP_COLORKEY);
	gSpecOpBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICGAZEU.BMP", BMP_COLORKEY);
	gSpecOpBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICGAZEO.BMP", BMP_COLORKEY);
	gSpecOpBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICGAZED.BMP", BMP_COLORKEY);
	gSpecOpBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICCURSEU.BMP", BMP_COLORKEY);
	gSpecOpBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICCURSEO.BMP", BMP_COLORKEY);
	gSpecOpBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICCURSED.BMP", BMP_COLORKEY);
	gSpecOpBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICVAMPU.BMP", BMP_COLORKEY);
	gSpecOpBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICVAMPO.BMP", BMP_COLORKEY);
	gSpecOpBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICVAMPD.BMP", BMP_COLORKEY);
	gSpecOpBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICHIDEU.BMP", BMP_COLORKEY);
	gSpecOpBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICHIDEO.BMP", BMP_COLORKEY);
	gSpecOpBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICHIDED.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_FIGHT][BALL_UP] = Bmp16_MaskLoadFromBMP("ICSWORDU.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_FIGHT][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICSWORDO.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_FIGHT][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICSWORDD.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_SPELL][BALL_UP] = Bmp16_MaskLoadFromBMP("ICSORCEU.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_SPELL][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICSORCEO.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_SPELL][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICSORCED.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_THIEF][BALL_UP] = Bmp16_MaskLoadFromBMP("ICTHIEFU.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_THIEF][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICTHIEFO.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_THIEF][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICTHIEFD.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_USE][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_USE][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_USE][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_TALK][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCTLKU.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_TALK][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCTLKO.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_TALK][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCTLKD.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_DRAG][BALL_UP] = Bmp16_MaskLoadFromBMP("ICDRAGU.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_DRAG][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICDRAGO.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_DRAG][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICDRAGD.BMP", BMP_COLORKEY);
	gBallIcon[HOTKEY_SPECOP][BALL_UP] = gSpecOpBall[0][BALL_UP];
	gBallIcon[HOTKEY_SPECOP][BALL_OVER] = gSpecOpBall[0][BALL_OVER];
	gBallIcon[HOTKEY_SPECOP][BALL_DOWN] = gSpecOpBall[0][BALL_DOWN];
	gBallIcon[BALLICON_CAMERA][BALL_UP] = Bmp16_MaskLoadFromBMP("ICCAM3U.BMP", BMP_COLORKEY);
	gBallIcon[BALLICON_CAMERA][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICCAM3O.BMP", BMP_COLORKEY);
	gBallIcon[BALLICON_CAMERA][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICCAM3D.BMP", BMP_COLORKEY);
	gPcstIcon[0][BALL_UP] = Bmp16_MaskLoadFromBMP("PCSTIU.BMP", BMP_COLORKEY);
	gPcstIcon[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("PCSTIO.BMP", BMP_COLORKEY);
	gPcstIcon[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("PCSTID.BMP", BMP_COLORKEY);
	gPcstIcon[1][BALL_UP] = Bmp16_MaskLoadFromBMP("PCSTMU.BMP", BMP_COLORKEY);
	gPcstIcon[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("PCSTMO.BMP", BMP_COLORKEY);
	gPcstIcon[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("PCSTMD.BMP", BMP_COLORKEY);
	gPcstIcon[2][BALL_UP] = Bmp16_MaskLoadFromBMP("PCSTAU.BMP", BMP_COLORKEY);
	gPcstIcon[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("PCSTAO.BMP", BMP_COLORKEY);
	gPcstIcon[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("PCSTAD.BMP", BMP_COLORKEY);
	gPcstIcon[3][BALL_UP] = Bmp16_MaskLoadFromBMP("PCSTSU.BMP", BMP_COLORKEY);
	gPcstIcon[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("PCSTSO.BMP", BMP_COLORKEY);
	gPcstIcon[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("PCSTSD.BMP", BMP_COLORKEY);
	gPcstIcon[4][BALL_UP] = Bmp16_MaskLoadFromBMP("PCSTJU.BMP", BMP_COLORKEY);
	gPcstIcon[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("PCSTJO.BMP", BMP_COLORKEY);
	gPcstIcon[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("PCSTJD.BMP", BMP_COLORKEY);
	gPcstIcon[5][BALL_UP] = Bmp16_MaskLoadFromBMP("PCSTXU.BMP", BMP_COLORKEY);
	gPcstIcon[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("PCSTXO.BMP", BMP_COLORKEY);
	gPcstIcon[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("PCSTXD.BMP", BMP_COLORKEY);
	gOpBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICQUITU.BMP", BMP_COLORKEY);
	gOpBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICQUITO.BMP", BMP_COLORKEY);
	gOpBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICQUITD.BMP", BMP_COLORKEY);
	gOpBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICCONFU.BMP", BMP_COLORKEY);
	gOpBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICCONFO.BMP", BMP_COLORKEY);
	gOpBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICCONFD.BMP", BMP_COLORKEY);
	gOpBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICSAVEU.BMP", BMP_COLORKEY);
	gOpBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICSAVEO.BMP", BMP_COLORKEY);
	gOpBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICSAVED.BMP", BMP_COLORKEY);
	gStatBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICRENPCU.BMP", BMP_COLORKEY);
	gStatBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICRENPCO.BMP", BMP_COLORKEY);
	gStatBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICRENPCD.BMP", BMP_COLORKEY);
	gStatBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICDELPCU.BMP", BMP_COLORKEY);
	gStatBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICDELPCO.BMP", BMP_COLORKEY);
	gStatBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICDELPCD.BMP", BMP_COLORKEY);
	gStatBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLVLUPU.BMP", BMP_COLORKEY);
	gStatBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLVLUPO.BMP", BMP_COLORKEY);
	gStatBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLVLUPD.BMP", BMP_COLORKEY);
	gStatBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gStatBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gStatBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gStatBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gStatBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gStatBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	gStatBall[5][BALL_UP] = Bmp16_MaskLoadFromBMP("ICRARRWU.BMP", BMP_COLORKEY);
	gStatBall[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICRARRWO.BMP", BMP_COLORKEY);
	gStatBall[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICRARRWD.BMP", BMP_COLORKEY);

	gParchTurn[0] = Bmp16_LoadFromBMP("PTURN00.BMP");
	gParchTurn[1] = Bmp16_LoadFromBMP("PTURN01.BMP");
	gSkillBox = Bmp16_LoadFromBMP("SKILLBOX.BMP");
	gNotReady = Bmp16_MaskLoadFromBMP("NOTREADY.BMP", BMP_COLORKEY);
	for (n = 0; n < MOVEARROWPIC_SLIDER; n++) {
		SetFileNum("MOVEARW0.BMP", name, n);
		gMoveArrow[n] = Bmp16_LoadFromBMP(name);
	}
	gMoveArrow[MOVEARROWPIC_SLIDER] = Bmp16_MaskLoadFromBMP("MOVEARW7.BMP", BMP_COLORKEY);
	gButtOP[0] = Bitmap_LoadFromBMP("OPBUTT00.BMP");
	gButtOP[1] = Bitmap_LoadFromBMP("OPBUTT01.BMP");
	gButtLO[BUTT_UP] = Bmp16_LoadFromBMP("TPBUTT00.BMP");
	gButtLO[BUTT_DOWN] = Bmp16_LoadFromBMP("TPBUTT01.BMP");
	gButtTAB = Bitmap_LoadFromBMP("LABTAB00.BMP");
	gButtSEL[0] = Bitmap_LoadFromBMP("SELBUT00.BMP");
	gButtSEL[1] = Bitmap_LoadFromBMP("SELBUT01.BMP");
	gSqButt[0] = Bmp16_LoadFromBMP("SQBUTT00.BMP");
	gSqButt[1] = Bmp16_LoadFromBMP("SQBUTT01.BMP");
	gPicButt[0] = Bmp16_LoadFromBMP("PCBUTT00.BMP");
	gPicButt[1] = Bmp16_LoadFromBMP("ITBUTT00.BMP");
	gIconButt[0] = Bmp16_LoadFromBMP("ITEMBT00.BMP");
	gIconButt[1] = Bmp16_LoadFromBMP("ITEMBT01.BMP");
	gLexiSkull = Bmp16_MaskLoadFromBMP("lexicon/LEXISKUL.BMP", 0);
	gMsgReqBack = Bmp16_MaskLoadFromBMP("NEWMSG.BMP", BMP_COLORKEY);
	gMsgReqIns = Bmp16_LoadFromBMP("MSGINSERT.BMP");
	gMsgButt[MSGBUTT_YES][BUTT_UP] = Bmp16_LoadFromBMP("YESUP.BMP");
	gMsgButt[MSGBUTT_YES][BUTT_DOWN] = Bmp16_LoadFromBMP("YESDP.BMP");
	gMsgButt[MSGBUTT_NO][BUTT_UP] = Bmp16_LoadFromBMP("NOUP.BMP");
	gMsgButt[MSGBUTT_NO][BUTT_DOWN] = Bmp16_LoadFromBMP("NODP.BMP");
	gMsgButt[MSGBUTT_OK][BUTT_UP] = Bmp16_LoadFromBMP("OKUP.BMP");
	gMsgButt[MSGBUTT_OK][BUTT_DOWN] = Bmp16_LoadFromBMP("OKDP.BMP");
	gMsgButt[MSGBUTT_STOP][BUTT_UP] = Bmp16_LoadFromBMP("TRAPBS0.BMP");
	gMsgButt[MSGBUTT_STOP][BUTT_DOWN] = Bmp16_LoadFromBMP("TRAPBS1.BMP");
	gTrapBack = Bmp16_LoadFromBMP("TRAPREQ3.BMP");
	gTrapStar = Bmp16_MaskLoadFromBMP("TRAPSTAR.BMP", BMP_COLORKEY);
	gTrapButt[0][BUTT_UP] = Bmp16_LoadFromBMP("TRAPBD0.BMP");
	gTrapButt[0][BUTT_DOWN] = Bmp16_LoadFromBMP("TRAPBD1.BMP");
	gTrapButt[1][BUTT_UP] = Bmp16_LoadFromBMP("TRAPBB0.BMP");
	gTrapButt[1][BUTT_DOWN] = Bmp16_LoadFromBMP("TRAPBB1.BMP");
	gTrapButt[2][BUTT_UP] = Bmp16_LoadFromBMP("TRAPBS0.BMP");
	gTrapButt[2][BUTT_DOWN] = Bmp16_LoadFromBMP("TRAPBS1.BMP");
	for (n = 0; n < TRAPDEV_NUMOF; n++) {
		sprintf(zStr, "DEVNM%02d.BMP", n);
		gTrapDev[TRAPDEV_NORMAL][n] = Bmp16_LoadFromBMP(zStr);
		sprintf(zStr, "DEVDK%02d.BMP", n);
		gTrapDev[TRAPDEV_DARK][n] = Bmp16_LoadFromBMP(zStr);
		sprintf(zStr, "DEVTW%02d.BMP", n);
		gTrapDev[TRAPDEV_TWEAK][n] = Bmp16_LoadFromBMP(zStr);
		sprintf(zStr, "DEVGD%02d.BMP", n);
		gTrapDev[TRAPDEV_GOOD][n] = Bmp16_LoadFromBMP(zStr);
	}
	LoadCompass();
	gSkyDrop = NULL;
	gSkyOrigPalette = NULL;
	gFadeView = 1;
	ConfigOptions_Load();
	Load_GameData();
	LoadItems();
	LoadItemIcons();
	InitLPCPortrait();
	InitPCPortrait();
	InitPCDisplay();
	Init_ShadowTexture();
	InitSpells();
	InitPlayers();
	NpcInitInterp();
	GMInitInterp();
	FXC_InitEFXList();
	InitAtmos();
	InitEFX();
	InitParticleSystem();
	jp_InitEmitterSys();
	jp_InitEmitterDescriptions();
	jp_ResetEmitterSys();
	PropEFX_Init();
	Model_CreateNULLModel();
	FireWall_InitItemLists();
	LoadSounds();
	InitPCSnapShot();
	GMData_Read();
	ClearKeyStates();
	ClearMouseButtons();
	SetWorldClockSpeed(12);
	SetWorldTime(gWorldStartTime);
	oldfpucw = &s_oldfpucw;
	ael_init_lists();
	fpu_mask_exceptions();
	Build128WarpTable();
	g_waterwad = NULL;
	g_watercycle = 0;
	jhpMap_InitBlocks();
	bspCache_InitLists();
	gMusicFlag = 1;
	if (gQuietFlag & QUIET_MUSIC)
		gMusicFlag = 0;
	CheckW95Msg();
	if (gCDFailure) {
		UseMousePointer(mousePtr[MPTR_POINT]);
		sprintf(zStr, spokestr[36], gCDFailure);
		D6Warn(zStr);
		return -1;
	}
	n = CDROMMediaCheck();
	while (n) {
		UseMousePointer(mousePtr[MPTR_POINT]);
		if (n == CDROM_NODRIVE)
			strcpy(zStr, spokestr[37]);
		else
			strcpy(zStr, spokestr[38]);
		if (!YNReq(zStr))
			return -1;
		n = CDROMMediaCheck();
	}
	n = CD_Overburn_Verify();
	if (g_CardFlag && g_bTimerFailed)
		return -1;
	if (!n) {
		strcpy(zStr, spokestr[163]);
		D6Warn(zStr);
		return -1;
	}
	return 0;
}

void UnloadFonts(void)
{
	int i = 0;

	while (i < NUM_FONTS) {
		if (gFont[i])
			Font_Free(gFont[i]);
		i++;
	}
	for (i = 0; i < FontPalNDX; i++) {
		if (FontPAL[i]) {
			Pal16_Free(FontPAL[i]);
			FontPAL[i] = NULL;
		}
	}
	FontPalNDX = 0;
}

void DoneStuff(void)
{
	long i;
	int j;

	jhpMap_FreeBlocks();
	Card_SetTimerThread(CARDTIMER_STOP);
	ConfigOptions_Write();
	GMData_Write();
	for (i = 0; i < DEADPORTRAIT_NUMOF; i++)
		if (gDeadPortrait[i])
			gDeadPortrait[i] = FreePCPortrait(gDeadPortrait[i]);
	DoneSpellHead();
	ClearSFXQueue();
	for (i = 0; i < MAX_PC; i++)
		FreePCTalk(i);
	DonePCSnapShot();
	if (gMusicFlag)
		StopCDMusic();
	if (gDP)
		Network_DoneNetwork();
	UnloadSounds();
	FXC_PurgeAll();
	Model_DestroyNULLModel();
	PropEFX_Destroy();
	jp_FreeEmitterSys();
	FreeParticleSystem();
	DoneEFX();
	GMDoneInterp();
	NpcDoneInterp();
	DonePCDisplay();
	DoneLPCPortrait();
	DonePCPortrait();
	FreeItemIcons();
	UnloadCompass();
	for (i = 0; i < TRAPDEV_NUMOF; i++) {
		for (j = 0; j < NUM_TRAPDEVSTATES; j++)
			Bitmap_Free(gTrapDev[j][i]);
	}
	for (i = 0; i < TRAPBUTT_NUMOF; i++) {
		Bitmap_Free(gTrapButt[i][BUTT_DOWN]);
		Bitmap_Free(gTrapButt[i][BUTT_UP]);
	}
	Bitmap_Free(gTrapStar);
	Bitmap_Free(gTrapBack);
	for (i = 0; i < MSGBUTT_NUMOF; i++) {
		Bitmap_Free(gMsgButt[i][BUTT_UP]);
		Bitmap_Free(gMsgButt[i][BUTT_DOWN]);
	}
	Bitmap_Free(gMsgReqIns);
	Bitmap_Free(gMsgReqBack);
	Bitmap_Free(gLexiSkull);
	Bitmap_Free(gIconButt[1]);
	Bitmap_Free(gIconButt[0]);
	Bitmap_Free(gPicButt[0]);
	Bitmap_Free(gPicButt[1]);
	Bitmap_Free(gSqButt[1]);
	Bitmap_Free(gSqButt[0]);
	Bitmap_Free(gButtSEL[1]);
	Bitmap_Free(gButtSEL[0]);
	Bitmap_Free(gButtTAB);
	Bitmap_Free(gButtLO[BUTT_DOWN]);
	Bitmap_Free(gButtLO[BUTT_UP]);
	Bitmap_Free(gButtOP[1]);
	Bitmap_Free(gButtOP[0]);
	for (i = 0; i < MOVEARROWPIC_NUMOF; i++)
		Bitmap_Free(gMoveArrow[i]);
	Bitmap_Free(gNotReady);
	Bitmap_Free(gSkillBox);
	Bitmap_Free(gParchTurn[1]);
	Bitmap_Free(gParchTurn[0]);
	for (i = 0; i < SCROLLBUTT_NUMOF; i++)
		Bitmap_Free(gScrollButt[i]);
	for (i = 0; i < PCNEXTBUTT_NUMOF; i++)
		Bitmap_Free(gPCNextButt[i]);
	for (i = 0; i < SPECOPBALL_NUMOF; i++) {
		Bitmap_Free(gSpecOpBall[i][BALL_DOWN]);
		Bitmap_Free(gSpecOpBall[i][BALL_OVER]);
		Bitmap_Free(gSpecOpBall[i][BALL_UP]);
	}
	for (i = 0; i < BALLICON_NUMOF; i++) {
		if (i != HOTKEY_SPECOP) {
			Bitmap_Free(gBallIcon[i][BALL_DOWN]);
			Bitmap_Free(gBallIcon[i][BALL_OVER]);
			Bitmap_Free(gBallIcon[i][BALL_UP]);
		}
	}
	for (i = 0; i < PCSTICON_NUMOF; i++) {
		Bitmap_Free(gPcstIcon[i][BALL_DOWN]);
		Bitmap_Free(gPcstIcon[i][BALL_OVER]);
		Bitmap_Free(gPcstIcon[i][BALL_UP]);
	}
	for (i = 0; i < OPBALL_NUMOF; i++) {
		Bitmap_Free(gOpBall[i][BALL_DOWN]);
		Bitmap_Free(gOpBall[i][BALL_OVER]);
		Bitmap_Free(gOpBall[i][BALL_UP]);
	}
	for (i = 0; i < STATBALL_NUMOF; i++) {
		Bitmap_Free(gStatBall[i][BALL_DOWN]);
		Bitmap_Free(gStatBall[i][BALL_OVER]);
		Bitmap_Free(gStatBall[i][BALL_UP]);
	}
	Bitmap_Free(gDirArrow);
	for (i = 0; i < ITEMBOX_NUMOF; i++) {
		Bitmap_Free(gItemBoxIcon[i][BUTT_DOWN]);
		Bitmap_Free(gItemBoxIcon[i][BUTT_UP]);
	}
	Bitmap_Free(gMainSpellBall[2]);
	Bitmap_Free(gMainSpellBall[1]);
	Bitmap_Free(gMainSpellBall[0]);
	Bitmap_Free(gMainSpellOverlay);
	Bitmap_Free(gMainTTop);
	Bitmap_Free(gMainRost);
	Bitmap_Free(gMainBott);
	Bitmap_Free(gMainLeft);
	DoneTreasureLists();
	UnloadFonts();
	DoneStrings();
	Texlist_Free();
}

void WaitForNetAcknoTimeout(int duration)
{
	int deadline = MMClockTicks() + duration;

	while (gLocalAckno == ACKNO_WAIT) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if ((int)MMClockTicks() > deadline) {
			gLocalAckno = ACKNO_FAIL;
			gLocalAcknoData = 0;
			return;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
}

void WaitForNetAckno(void)
{
	while (gLocalAckno == ACKNO_WAIT) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
}

int PlayerIndex(int id)
{
	int i = 0;

	while (i < MAX_PLAYERS) {
		if (id == gPlayerIds[i])
			return i;
		i++;
	}
	D6Debug("DEEP6: PLAYERINDEX == -1", 1);
	return -1;
}

void NewPLoc(int location)
{
	int i = PlayerIndex(gLocalPlayer);

	if (i == -1) {
		D6Debug("DEEP6: NEWPLOC PlayerIndex == -1", 1);
		return;
	}
	gPlayerLoc[i] = location;
	gGamePLoc = location;
	if (gMultiPlayer)
		NetMsg_PLOC(location);
}

void Deep6Multi(void)
{
	int status;

	if (gDP) {
		Network_DoneNetwork();
		gMultiPlayer = gController = gServer = gClient = 0;
	}
	status = Network_InitNetwork();
	if (status == NETINIT_FAILED) {
		sprintf(zStr, "Error Initializing Network!");
		D6Err(zStr);
		return;
	}
	if (status == NETINIT_HOST) {
		gGameState = GS_TOWN;
		gClient = 0;
		gServer = 1;
		gController = 1;
		gMultiPlayer = 1;
		controllerIDidx = 0;
		return;
	}
	if (status == NETINIT_JOIN) {
		gGameState = GS_TOWN;
		gLocalAckno = ACKNO_WAIT;
		gClient = 1;
		gMultiPlayer = 1;
		gController = gServer = 0;
		controllerIDidx = 0;
		do {
			if (g_CardFlag)
				Card_InitScene();
			CheckW95Msg();
			if (g_CardFlag)
				Card_CompleteScene(SCENE_NOVIEW);
		} while (gLocalAckno == ACKNO_WAIT);
		return;
	}
	if (!gMenuBack)
		gMenuBack = Bmp16_LoadFromBMP("LOGO.BMP");
	MPC_DoWizard();
}

static void CreditScreenBuild(int refresh)
{
	Point at;

	at.x = 0;
	at.y = 0;
	D6_Bitmap_Draw16(gCreditBack, gCanvas, at);
	nMouseFields = 0;
	if (refresh)
		Screen_Update();
}

static void HandleCreditScreen(void)
{
	int mouse, refresh;

	if (!gCreditBack)
		gCreditBack = Bmp16_LoadFromBMP("CREDITS.BMP");
	CreditScreenBuild(1);
	refresh = 0;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gProcButtons = 0;
	while (gGameState == GS_CREDITS) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		mouse = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (GetAsyncKeyState(VK_ESCAPE) & 1)
			gGameState = GS_MAIN;
		if (GetAsyncKeyState(VK_RETURN) & 1)
			gGameState = GS_MAIN;
		if (GetAsyncKeyState(VK_SPACE) & 1)
			gGameState = GS_MAIN;
		if (gProcButtons) {
			gProcButtons = 0;
			gGameState = GS_MAIN;
		}
		if (mouse) {
			switch (mouse) {
			case -3: break;
			case -2: break;
			case -1:
				break;
			case 1:
				gGameState = GS_MAIN;
				break;
			}
		} else if (refresh) {
			CreditScreenBuild(1);
			refresh = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	Bitmap_Free(gCreditBack);
	gCreditBack = NULL;
}

char *GetMovieFileName(int movie, char *path)
{
	if (movie < 0 || movie >= NUM_MOVIES)
		movie = 0;
	if (gMovieNum)
		movie = gMovieNum % 2;
	strcpy(path, gFilePath[PATH_MOVIE]);
	strcat(path, moviename[movie]);
	return path;
}

static void PlayAMovie(const char *name, int track)
{
	gMouseNoDraw = 1;
	Canvas_Clear(gCanvas);
	Screen_Update();
	if (gMusicFlag)
		StopCDMusic();
	CheckW95Msg();
	UnloadSounds();
	CheckW95Msg();
	if (track < 0 || track > 2)
		track = 0;
	BinkVid_Init();
	BinkVid_Play(name, gCanvas->surface, gCanvas->pitch, gCanvas->size.height,
	    0, 0, track);
	CheckW95Msg();
	CheckW95Msg();
	LoadSounds();
	CheckW95Msg();
	gMouseNoDraw = 0;
}

static void HandleIntro(int first)
{
	FILE *file;
	char message[256], path[256];
	int again;

	if (first) {
		file = fopen("INTROOFF.DAT", "rt");
		if (!file) {
			file = fopen("INTROOFF.DAT", "wt");
			if (file)
				fclose(file);
		} else {
			fclose(file);
			goto finished;
		}
	}
	Canvas_Clear(gCanvas);
	Screen_Update();
	GetMovieFileName(0, path);
	do {
		if (access(path, 0) == 0) {
			PlayAMovie(path, 0);
			again = 0;
		} else {
			UseMousePointer(mousePtr[MPTR_POINT]);
			if (gDaveLetMeIn)
				again = 0;
			else {
				strcpy(gFilePath[PATH_MOVIE], gFilePath[PATH_CDROM]);
				sprintf(message, spokestr[93], 2);
				D6Warn(message);
				again = 1;
			}
		}
	} while (again);
finished:
	if (gMusicFlag)
		StartCDMusic();
	gGameState = GS_MAIN;
}

void EventMovie(int event, int wait)
{
	char message[256];
	char path[256];
	int disc = 2;
	int again;
	int track;

	g_PCSnapPTR = NULL;
	Canvas_Clear(gCanvas);
	Screen_Update();
	GetMovieFileName(event, path);
	track = event - 1;
	if (track < 0 || track > 2)
		track = 0;
	do {
		if (access(path, 0) == 0) {
			PlayAMovie(path, track);
			again = 0;
		} else {
			UseMousePointer(mousePtr[MPTR_POINT]);
			if (gDaveLetMeIn)
				again = 0;
			else {
				strcpy(gFilePath[PATH_MOVIE], gFilePath[PATH_CDROM]);
				sprintf(message, spokestr[93], disc);
				D6Warn(message);
				again = 1;
			}
		}
	} while (again);
	if (gMusicFlag)
		StartCDMusic();
}

void MainBuild(int refresh)
{
	Point at;
	int x;

	at.x = 0;
	at.y = 0;
	D6_Bitmap_Draw16(gMenuBack, gCanvas, at);
	nMouseFields = 0;
	x = SCREEN_WIDTH / 2 - gButtLO[BUTT_UP]->size.width / 2;
	SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
	MakeLOButt(LOBUTT_QUIT, spokestr[39], x, 382);
	MakeLOButt(LOBUTT_CREDITS, spokestr[44], x, 352);
	MakeLOButt(LOBUTT_INTRO, spokestr[43], x, 322);
	MakeLOButt(LOBUTT_START, spokestr[147], x, 292);
	if (refresh)
		Screen_Update();
}

void Deep6Main(void)
{
	int mouse, refresh;

	Card_SetTimerThread(CARDTIMER_START);
	if (gDP)
		Network_DoneNetwork();
	InitPlayers();
	gController = gMultiPlayer = gServer = gClient = 0;
	controllerIDidx = 0;
	gLocalN = 0;
	gPartyN = 0;
	if (!gMenuBack)
		gMenuBack = Bmp16_LoadFromBMP("LOGO.BMP");
	CheckW95Msg();
	MainBuild(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	refresh = 0;
	while (gGameState == GS_MAIN) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		mouse = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (mouse) {
			switch (mouse) {
			case -3:
			case -2:
			case -1:
				break;
			case LOBUTT_QUIT + 1:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				BlinkLOButt(LOBUTT_QUIT);
				gGameState = GS_EXIT;
				break;
			case LOBUTT_CREDITS + 1:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				BlinkLOButt(LOBUTT_CREDITS);
				gGameState = GS_CREDITS;
				break;
			case LOBUTT_INTRO + 1:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				BlinkLOButt(LOBUTT_INTRO);
				gGameState = GS_INTRO;
				break;
			case LOBUTT_START + 1:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				BlinkLOButt(LOBUTT_START);
				gGameState = GS_TOWN;
				FadeOut(gCanvas);
				gFadeInFlag = 1;
				break;
			}
		} else if (refresh) {
			MainBuild(1);
			refresh = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	if (gGameState == GS_TOWN || gGameState == GS_EXIT) {
		Card_SetTimerThread(CARDTIMER_START);
		Bitmap_Free(gMenuBack);
		gMenuBack = NULL;
		Card_SetTimerThread(CARDTIMER_STOP);
	}
}

void DrawMain(void)
{
	Point at;

	at.x = 0;
	at.y = 0;
	D6_Bitmap_Draw16(gMainLeft, gCanvas, at);
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_HEIGHT;
	D6_Bitmap_Draw16(gMainBott, gCanvas, at);
}

void DrawTextLip(void)
{
}

void DrawMainLip(void)
{
}

void ResetAdventures(int resetParty)
{
	char name[80];
	long i;

	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	strcpy(name, "D6WORLD.DAT");
	if (!access(name, 0))
		unlink(name);
	for (i = 0; i < SPOKE_NUMOF; i++) {
		sprintf(name, "D6SEG%02d.GAM", i);
		if (!access(name, 0))
			unlink(name);
	}
	for (i = 0; i < MAX_ROSTER; i++) {
		sprintf(name, "JOURNAL.%03d", i);
		if (!access(name, 0))
			unlink(name);
	}
	for (i = 0; i < SHOPFILE_NUMOF; i++) {
		sprintf(name, townshopDataFileName[i]);
		if (!access(name, 0))
			unlink(name);
	}
	Levelmap_ResetMasks();
	jhpMap_ResetFogMasks();
	jhpMap_DeleteMarkerDataFiles();
	if (resetParty) {
		PartyToInn();
		ResetPCCharacters();
		gGarethFlag = 1;
		gPartyWarshipFlag = 0;
		gGMUniqueBits = 0;
		gNewInfoReady = 1;
		UseMousePointer(mousePtr[MPTR_POINT]);
	}
}

void ReadPCPortrait(int slot)
{
	int number = MyPCPortrait(pc + slot);

	if (gPCPortNum[slot] != number) {
		if (gPCPortPic[slot])
			gPCPortPic[slot] = FreePCPortrait(gPCPortPic[slot]);
		gPCPortNum[slot] = number;
		gPCPortPic[slot] = LoadPCPortrait(number);
	}
}

void ReadLPCPortrait(int slot)
{
	int number = MyPCPortrait(lpc + slot);

	if (gLPCPortNum[slot] != number) {
		if (gLPCPortPic[slot])
			gLPCPortPic[slot] = FreePCPortrait(gLPCPortPic[slot]);
		gLPCPortNum[slot] = number;
		gLPCPortPic[slot] = LoadPCPortrait(number);
	}
}

void InitPCPortrait(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		gPCPortNum[i] = -1;
		gPCPortPic[i] = NULL;
	}
}

void InitLPCPortrait(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		gLPCPortNum[i] = -1;
		gLPCPortPic[i] = NULL;
	}
}

void DonePCPortrait(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		if (gPCPortPic[i])
			gPCPortPic[i] = FreePCPortrait(gPCPortPic[i]);
		gPCPortNum[i] = -1;
	}
}

void DoneLPCPortrait(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		if (gLPCPortPic[i])
			gLPCPortPic[i] = FreePCPortrait(gLPCPortPic[i]);
		gLPCPortNum[i] = -1;
	}
}

void PlayLocalParty(void)
{
	int i;

	gPartyN = gLocalN;
	for (i = 0; i < MAX_PC; i++) {
		gPartyI[i] = gLocalI[i];
		gPartyU[i] = 1;
		gPartyF[i] = 0;
		gPartyS[i] = gLocalS[i];
		memcpy(&pc[i], &lpc[i], sizeof(pc[i]));
		ReadPCPortrait(i);
	}
	gLocalN = 0;
	for (i = 0; i < MAX_PC; i++) {
		gLocalS[i] = 0;
		gLocalI[i] = 0;
	}
}

void Deep6PreSpoke(void)
{
	int i, player;
	long slot;

	if (gLocalN < 1)
		return;
	gConPC = gLocalI[0];
	if (lpc[gConPC].status) {
		sprintf(zStr, spokestr[45], lpc[gConPC].name);
		D6Warn(zStr);
		gGameState = GS_TOWN;
		return;
	}
	gLocalAckno = ACKNO_WAIT;
	NetMsg_REQPARTY();
	WaitForNetAckno();
	gLocalAckno = ACKNO_WAIT;
	NetMsg_ADDPC(&lpc[gConPC]);
	WaitForNetAckno();
	if (gLocalAckno != ACKNO_OK) {
		sprintf(zStr, spokestr[46], lpc[gConPC].name);
		D6Warn(zStr);
		gGameState = GS_TOWN;
		return;
	}
	player = gLocalAcknoData;
	memcpy(&pc[player], &lpc[gConPC], sizeof(PC));
	ReadPCPortrait(player);
	for (slot = 0; slot < INVENTORY_NUMOF; slot++)
		if (pc[player].inventory[slot].id > 0)
			NetMsg_PCITEM(gPlayerIds[controllerIDidx], player, slot, &pc[player].inventory[slot]);
	gLocalS[gConPC] = 0;
	gLocalN--;
	for (i = 0; i < gLocalN; i++)
		gLocalI[i] = gLocalI[i + 1];
	gGameState = GS_SPOKE;
}

void InitParty(void)
{
	long i;

	gLocalN = 0;
	for (i = 0; i < MAX_PC; i++)
		gLocalS[i] = 0;
	gPartyN = 0;
	for (i = 0; i < MAX_PC; i++) {
		gPartyS[i] = 0;
		gPartyU[i] = 1;
		gPlayerReview[i] = 0;
		gPCLatchProp[i] = 0;
	}
	PartyResetToInn();
	ClearPCOrders(-2);
	InitPCMounts();
}

void SaveLocalParty(void)
{
	int i;

	for (i = 0; i < gLocalN; i++)
		RecordPC(lpc + gLocalI[i], -1);
	GMData_Write();
}

void SetSpokeEntry(void)
{
	switch (gTownNumber) {
	case TOWN_VALEIA: gSpokeNumber = SPOKE_OUTDOOR0; break;
	case TOWN_ISHADNHA:
		if (gSpokeEntryNum) {
			gSpokeNumber = SPOKE_OUTDOOR1;
			gSpokeEntryNum = 1;
		} else {
			gSpokeEntryNum = 2;
			gSpokeNumber = SPOKE_OUTDOOR0;
		}
		break;
	case TOWN_BRIMLOCH:
		if (gSpokeEntryNum) {
			gSpokeNumber = SPOKE_OUTDOOR2;
			gSpokeEntryNum = 1;
		} else
			gSpokeNumber = SPOKE_OUTDOOR1;
		break;
	}
}

void PlayDeep6(void)
{
	int town;

	if (InitStuff() == -1) {
		gEndDeep6 = 1;
	} else {
		CheckW95Msg();
		Card_SetTimerThread(CARDTIMER_STOP);
		HandleIntro(1);
		Card_SetTimerThread(CARDTIMER_START);
		CheckW95Msg();
		InitParty();
		InitTown(gTownNumber);
		gEndDeep6 = 0;
		gGameState = GS_MAIN;
		Card_SetTimerThread(CARDTIMER_STOP);
		if (g_CardFlag)
			Card_InitLightFade();
		while (!gEndDeep6) {
			switch (gGameState) {
			case GS_MAIN:
				Deep6Main();
				break;
			case GS_MULTI:
				town = gTownNumber;
				Deep6Multi();
				if (town != gTownNumber) {
					DoneTown();
					InitTown(gTownNumber);
				}
				break;
			case GS_GRAVEYARD:
				PartyToTempleGraveyard();
				gGameState = GS_TOWN;
				break;
			case GS_TOWN:
				Deep6Town();
				break;
			case GS_INN:
				Deep6TownInn();
				if (gGarethFlag && gLocalN > 0)
					gInitGarethFlag = 1;
				break;
			case GS_HALL:
				Deep6Hall();
				SaveLocalParty();
				break;
			case GS_YARD:
				Deep6Yard();
				SaveLocalParty();
				break;
			case GS_SMIT:
				Deep6Smit();
				SaveLocalParty();
				break;
			case GS_TEMPLE:
				Deep6Temple();
				SaveLocalParty();
				break;
			case GS_MAGE:
				Deep6Mage();
				SaveLocalParty();
				break;
			case GS_TAVERN:
				Deep6Tavern();
				SaveLocalParty();
				break;
			case GS_DOJO:
				Deep6BushiDojo();
				SaveLocalParty();
				break;
			case GS_PAWN:
				Deep6Pawn();
				SaveLocalParty();
				break;
			case GS_SPOKE:
				if (gMultiPlayer)
					Deep6PreSpoke();
				else
					PlayLocalParty();
				if (gGameState == GS_SPOKE) {
					Card_SetTimerThread(CARDTIMER_START);
					DoneTown();
					PartyToInn();
					SetSpokeEntry();
					Deep6Spoke("", 0);
					Card_SetTimerThread(CARDTIMER_START);
					ClearSFXQueue();
					DonePCSnapPic();
					InitTown(gTownNumber);
					Card_SetTimerThread(CARDTIMER_STOP);
				}
				break;
			case GS_LOADGAME:
				gGameState = GS_TOWN;
				if (!gMultiPlayer) {
					if (!SaveRestore_Display(&lpc[gConPC], gConPC, gConPC, 1)) {
						Card_SetTimerThread(CARDTIMER_START);
						gGameState = GS_SPOKE;
						DoneTown();
						PartyToInn();
						Deep6Spoke(gSaveName, 1);
						Card_SetTimerThread(CARDTIMER_START);
						ClearSFXQueue();
						DonePCSnapPic();
						InitTown(gTownNumber);
						Card_SetTimerThread(CARDTIMER_STOP);
					} else
						gGameState = GS_TOWN;
				}
				break;
			case GS_EXIT:
				gEndDeep6 = 1;
				break;
			case GS_CREDITS:
				HandleCreditScreen();
				break;
			case GS_INTRO:
				DoneTown();
				HandleIntro(0);
				gMovieNum = 0;
				gMovieEscape = 1;
				CheckW95Msg();
				InitTown(gTownNumber);
				break;
			}
		}
		CheckW95Msg();
		if (gMusicFlag)
			StopCDMusic();
		CheckW95Msg();
		DoneTown();
	}
	DoneStuff();
}
