#pragma once
#include "BaseBlank.h"
#include <array>
#include <algorithm>
#include <cmath>
namespace edw::materials {
enum Shape { Cloth, Plate, Gem, Block };
struct Profile {
    const char* name; Shape shape; Vec color;
    float mass, flexibility, wind, roughness, shine, damping;
};
// Relative game-simulation coefficients, not laboratory material constants.
// IDs are append-only: existing EDW_MODEL_8 selections retain their meaning.
inline constexpr Profile profiles[]={
    {"ORIGINAL",Cloth,{.45f,.45f,.45f},1,.55f,.65f,.65f,.06f,.75f},
    {"SEDA",Cloth,{.65f,.16f,.28f},.32f,.95f,1,.27f,.28f,.48f},
    {"GAMUZA",Cloth,{.48f,.29f,.16f},.75f,.57f,.63f,.90f,.015f,.85f},
    {"METAL",Plate,{.53f,.57f,.63f},3.8f,0,0,.22f,.55f,1},
    {"CUERO NEGRO",Cloth,{0.2004f,0.1828f,0.2039f},1.25f,.28f,.30f,0.4685f,.13f,.88f},
    {"CUERO CAFE",Cloth,{0.3661f,0.2182f,0.1372f},1.25f,.28f,.30f,0.5412f,.12f,.88f},
    {"POLIESTER",Cloth,{0.2071f,0.3880f,0.5752f},.48f,.76f,.88f,0.3935f,.10f,.61f},
    {"ALGODON",Cloth,{.79f,.73f,.61f},.65f,.72f,.77f,.77f,.035f,.78f},
    {"LANA",Cloth,{.46f,.42f,.51f},1.05f,.57f,.59f,.91f,.018f,.83f},
    {"LINO",Cloth,{.72f,.65f,.43f},.57f,.70f,.83f,.72f,.04f,.75f},
    {"ORO",Plate,{.78f,.59f,.26f},5.2f,0,0,.16f,.66f,1},
    {"DIAMANTE ROSA",Gem,{0.8560f,0.5261f,0.6777f},2.4f,0,0,0.1110f,.85f,1},
    {"PLATA",Plate,{.70f,.75f,.80f},4.3f,0,0,.17f,.60f,1},
    {"MADERA",Block,{.48f,.29f,.13f},1.6f,0,0,.76f,.04f,1},
    {"PELAJE",Cloth,{.65f,.36f,.19f},.85f,.65f,.64f,.96f,.01f,.90f},
    {"JADE",Gem,{.17f,.52f,.38f},2.2f,0,0,.24f,.40f,1},
    {"PIEL DE TIGRE",Cloth,{0.5979f,0.4070f,0.1975f},1.2f,.47f,.45f,0.8180f,.04f,.88f},
    {"PIEL DE LEOPARDO",Cloth,{0.5782f,0.4452f,0.2668f},1.1f,.52f,.49f,0.8302f,.05f,.85f},
    {"LATEX",Cloth,{0.2684f,0.2088f,0.3281f},.72f,.81f,.28f,0.1195f,.93f,.84f},
    {"BROCADO",Cloth,{0.5126f,0.2064f,0.2335f},.92f,.48f,.55f,0.3988f,.32f,.76f},
    {"SATEN",Cloth,{0.6409f,0.3687f,0.4972f},.4f,.9f,.92f,0.2867f,.47f,.57f},
    {"TERCIOPELO",Cloth,{.43f,.13f,.25f},.96f,.61f,.52f,.82f,.09f,.83f},
    {"GASA",Cloth,{0.3812f,0.4198f,0.4441f},.18f,.98f,1.f,0.6597f,.07f,.42f},
    {"CANAMO",Cloth,{0.6123f,0.4913f,0.2900f},.84f,.54f,.58f,0.8751f,.02f,.85f},
    {"ACOLCHADO",Cloth,{0.2125f,0.2683f,0.3732f},1.23f,.37f,.41f,0.7272f,.06f,.93f},
    {"COTA DE MALLA",Cloth,{0.2790f,0.2943f,0.3057f},2.9f,.32f,.09f,0.4455f,.43f,.95f},
    {"HIERRO",Plate,{.38f,.36f,.35f},4.1f,0,0,.63f,.23f,1},
    {"ACERO PULIDO",Plate,{0.5950f,0.6393f,0.6837f},3.95f,0,0,0.1310f,.81f,1},
    {"BRONCE",Plate,{.63f,.42f,.21f},4.35f,0,0,.38f,.44f,1},
    {"COBRE",Plate,{.77f,.39f,.23f},4.5f,0,0,.26f,.54f,1},
    {"ACERO DAMASCO",Plate,{0.5604f,0.5950f,0.6334f},4,0,0,0.2096f,.63f,1},
    {"ESCAMAS",Cloth,{.31f,.43f,.44f},2.45f,.21f,.12f,.37f,.36f,.97f},
    {"TIERRA",Block,{0.4540f,0.3132f,0.1965f},2.f,0,0,0.9152f,0.0475f,.85f},
    {"ROCA",Block,{0.3938f,0.3891f,0.3784f},2.f,0,0,0.8529f,0.0824f,.85f},
    {"MUSGO",Block,{0.2392f,0.3137f,0.0282f},2.f,0,0,0.8856f,0.0641f,.85f},
    {"CESPED",Block,{0.3283f,0.5212f,0.2023f},2.f,0,0,0.8536f,0.0820f,.85f},
    {"ARENA",Block,{0.8672f,0.7254f,0.4796f},2.f,0,0,0.8507f,0.0836f,.85f},
    {"ARCILLA",Block,{0.6909f,0.3787f,0.2499f},2.f,0,0,0.7195f,0.1571f,.85f},
    {"BARRO",Block,{0.3256f,0.2184f,0.1588f},2.f,0,0,0.2586f,0.4152f,.85f},
    {"GRAVA",Block,{0.4340f,0.3861f,0.3301f},2.f,0,0,0.8084f,0.1073f,.85f},
    {"NIEVE",Block,{0.8908f,0.9300f,0.9495f},2.f,0,0,0.6789f,0.1798f,.85f},
    {"CENIZA",Block,{0.4223f,0.3980f,0.4061f},2.f,0,0,0.9566f,0.0243f,.85f},
    {"OBSIDIANA",Block,{0.1866f,0.1594f,0.2217f},2.f,0,0,0.1295f,0.4875f,.85f},
    {"MARMOL",Block,{0.8676f,0.8421f,0.8149f},2.f,0,0,0.2733f,0.4069f,.85f},
    {"GRANITO",Block,{0.6181f,0.5750f,0.5435f},2.f,0,0,0.6101f,0.2183f,.85f},
    {"CALIZA",Block,{0.7908f,0.7282f,0.6027f},2.f,0,0,0.8186f,0.1016f,.85f},
    {"ARENISCA",Block,{0.7851f,0.5854f,0.3779f},2.f,0,0,0.7978f,0.1132f,.85f},
    {"CORTEZA",Block,{0.3664f,0.2490f,0.1740f},2.f,0,0,0.9087f,0.0511f,.85f},
    {"BAMBU",Block,{0.6320f,0.6281f,0.3336f},2.f,0,0,0.4313f,0.3185f,.85f},
    {"LADRILLO",Block,{0.7076f,0.3855f,0.2706f},2.f,0,0,0.8398f,0.0897f,.85f},
    {"CEMENTO",Block,{0.5956f,0.5917f,0.5637f},2.f,0,0,0.8800f,0.0672f,.85f},
    {"ADOQUIN",Block,{0.3980f,0.3838f,0.3627f},2.f,0,0,0.8035f,0.1101f,.85f},
    {"PAJA",Block,{0.7861f,0.6297f,0.3258f},2.f,0,0,0.9119f,0.0494f,.85f},
    {"YESO",Block,{0.8792f,0.8484f,0.7941f},2.f,0,0,0.8923f,0.0603f,.85f},
    {"CERAMICA",Block,{0.2589f,0.5399f,0.5674f},2.f,0,0,0.1932f,0.4518f,.85f},
    {"PAPEL",Cloth,{0.8951f,0.8263f,0.6718f},.7f,.73f,.8f,0.8830f,0.0655f,.85f},
    {"CUERDA",Block,{0.6495f,0.4947f,0.2927f},2.f,0,0,0.8810f,0.0666f,.85f},
    {"CARBON",Block,{0.1789f,0.1752f,0.1826f},2.f,0,0,0.7254f,0.1538f,.85f},
    {"TITANIO",Plate,{0.5566f,0.5726f,0.6401f},2.f,0,0,0.3087f,0.3871f,.85f},
    {"METAL OXIDADO",Plate,{0.5184f,0.3408f,0.2585f},2.f,0,0,0.6331f,0.2055f,.85f},
    {"CRISTAL",Gem,{0.5964f,0.7306f,0.7753f},2.f,0,0,0.1263f,0.5387f,.85f},
    {"PLUMAS",Cloth,{0.3086f,0.4762f,0.5007f},.7f,.73f,.8f,0.4927f,0.2841f,.85f},
    {"PIEL",Cloth,{0.7540f,0.5393f,0.4171f},.7f,.73f,.8f,0.5343f,0.2608f,.85f},
    {"HUESO",Block,{0.8479f,0.7838f,0.6389f},2.f,0,0,0.6300f,0.2072f,.85f},
    {"AGUA",Block,{0.8426f,0.9466f,0.9810f},2.f,0,0,0.0964f,0.5060f,.85f},
    {"HIELO",Gem,{0.5325f,0.7542f,0.8706f},2.f,0,0,0.3930f,0.3399f,.85f},
    {"MAGMA",Block,{0.3103f,0.1778f,0.0664f},2.f,0,0,0.7626f,0.1329f,.85f},
    {"SLIME",Block,{0.4862f,0.8227f,0.1592f},2.f,0,0,0.1776f,0.4605f,.85f},
    {"SANGRE",Block,{0.5049f,0.0491f,0.0745f},2.f,0,0,0.2037f,0.4459f,.85f},
    {"ACEITE",Block,{0.2390f,0.1830f,0.1935f},2.f,0,0,0.1372f,0.4832f,.85f},
    {"ACIDO",Block,{0.5887f,0.8208f,0.0761f},2.f,0,0,0.2248f,0.4341f,.85f},
    {"VENENO",Block,{0.4779f,0.1401f,0.6919f},2.f,0,0,0.3268f,0.3770f,.85f},
    {"MERCURIO",Block,{0.7428f,0.7696f,0.8117f},2.f,0,0,0.0804f,0.5150f,.85f},
    {"ENERGIA ESPIRITUAL",Block,{0.1372f,0.5897f,0.6515f},2.f,0,0,0.2071f,0.4440f,.85f},
    {"CRISTAL ESPIRITUAL",Gem,{0.3858f,0.2294f,0.6753f},2.f,0,0,0.1260f,0.4894f,.85f},
    {"METAL CELESTIAL",Plate,{0.5056f,0.4542f,0.6326f},2.f,0,0,0.2233f,0.4350f,.85f},
    {"PIEDRA LUNAR",Gem,{0.2760f,0.3385f,0.3980f},2.f,0,0,0.4482f,0.3090f,.85f},
    {"MATERIA OSCURA",Block,{0.1490f,0.0573f,0.2275f},2.f,0,0,0.1727f,0.4633f,.85f},
    {"ECTOPLASMA",Block,{0.1477f,0.6683f,0.5621f},2.f,0,0,0.2384f,0.4265f,.85f},
    {"SOMBRA",Block,{0.1036f,0.0923f,0.1696f},2.f,0,0,0.7349f,0.1485f,.85f},
    {"LUZ DIVINA",Block,{0.8675f,0.7379f,0.4332f},2.f,0,0,0.2169f,0.4386f,.85f},
    {"MATE",Block,{0.1550f,0.1650f,0.1800f},2.f,0,0,0.8899f,0.0616f,.85f},
    {"YUTE",Cloth,{0.6879f,0.5569f,0.3795f},1.1200f,0.4800f,0.5100f,0.9443f,0.0240f,0.8400f},
    {"FIELTRO",Cloth,{0.3563f,0.4348f,0.4047f},0.6300f,0.7400f,0.7700f,0.9329f,0.0288f,0.7300f},
    {"FRANELA",Cloth,{0.6216f,0.2371f,0.2202f},0.6300f,0.7400f,0.7700f,0.8947f,0.0453f,0.7300f},
    {"MEZCLILLA",Cloth,{0.1784f,0.3131f,0.4676f},1.1200f,0.4800f,0.5100f,0.7832f,0.0932f,0.8400f},
    {"LONA",Cloth,{0.7263f,0.6761f,0.5517f},1.1200f,0.4800f,0.5100f,0.8559f,0.0619f,0.8400f},
    {"CACHEMIRA",Cloth,{0.6510f,0.5031f,0.4545f},0.2900f,0.9400f,0.9600f,0.8737f,0.0543f,0.4900f},
    {"ENCAJE",Cloth,{0.5518f,0.5022f,0.4587f},0.2900f,0.9400f,0.9600f,0.6783f,0.1383f,0.4900f},
    {"TUL",Cloth,{0.4100f,0.4321f,0.4762f},0.2900f,0.9400f,0.9600f,0.6113f,0.1672f,0.4900f},
    {"ORGANZA",Cloth,{0.6897f,0.7806f,0.9163f},0.2900f,0.9400f,0.9600f,0.3491f,0.2799f,0.4900f},
    {"JACQUARD",Cloth,{0.2618f,0.3459f,0.3456f},0.6300f,0.7400f,0.7700f,0.6196f,0.1636f,0.7300f},
    {"SEDA BORDADA",Cloth,{0.2209f,0.3784f,0.3363f},0.2900f,0.9400f,0.9600f,0.3439f,0.2821f,0.4900f},
    {"SEDA ORIENTAL DORADA",Cloth,{0.5932f,0.2360f,0.2205f},0.2900f,0.9400f,0.9600f,0.2905f,0.3051f,0.4900f},
    {"CUERO CURTIDO",Cloth,{0.5240f,0.2587f,0.1382f},1.4800f,0.3100f,0.2900f,0.5888f,0.1768f,0.9000f},
    {"CUERO DESGASTADO",Cloth,{0.4590f,0.2911f,0.1801f},1.4800f,0.3100f,0.2900f,0.6290f,0.1595f,0.9000f},
    {"CUERO ENDURECIDO",Cloth,{0.2274f,0.1350f,0.1066f},1.4800f,0.3100f,0.2900f,0.4170f,0.2507f,0.9000f},
    {"CUERO TRENZADO",Cloth,{0.4664f,0.2236f,0.1225f},1.1200f,0.4800f,0.5100f,0.5039f,0.2133f,0.8400f},
    {"CUERO DE COCODRILO",Cloth,{0.1957f,0.2588f,0.1736f},1.4800f,0.3100f,0.2900f,0.4879f,0.2202f,0.9000f},
    {"PIEL DE SERPIENTE",Cloth,{0.4683f,0.4024f,0.2206f},1.4800f,0.3100f,0.2900f,0.3818f,0.2658f,0.9000f},
    {"PIEL DE LOBO",Cloth,{0.4591f,0.4483f,0.4337f},0.8400f,0.6400f,0.7500f,0.8601f,0.0602f,0.7800f},
    {"PIEL DE ZORRO",Cloth,{0.7073f,0.3561f,0.1538f},0.8400f,0.6400f,0.7500f,0.7873f,0.0915f,0.7800f},
    {"PIEL DE OSO",Cloth,{0.3506f,0.2421f,0.1879f},0.8400f,0.6400f,0.7500f,0.9390f,0.0262f,0.7800f},
    {"PIEL DE CONEJO",Cloth,{0.7050f,0.6241f,0.5733f},0.8400f,0.6400f,0.7500f,0.8698f,0.0560f,0.7800f},
    {"PIEL DE CIERVO",Cloth,{0.5942f,0.3900f,0.2351f},1.4800f,0.3100f,0.2900f,0.7672f,0.1001f,0.9000f},
    {"PIEL DE OVEJA",Cloth,{0.7172f,0.6826f,0.5944f},1.1200f,0.4800f,0.5100f,0.9504f,0.0213f,0.8400f},
    {"ARMADURA LAMELAR SAMURAI",Cloth,{0.4412f,0.2271f,0.2075f},2.8700f,0.2600f,0.1100f,0.3410f,0.2834f,0.9600f},
    {"PLACAS SUPERPUESTAS",Plate,{0.3940f,0.4371f,0.4796f},3.6400f,0.0000f,0.0000f,0.2910f,0.6239f,1.0000f},
    {"MALLA METALICA FINA",Cloth,{0.3023f,0.3394f,0.3491f},2.8700f,0.2600f,0.1100f,0.4455f,0.2384f,0.9600f},
    {"METAL MARTILLADO",Plate,{0.5452f,0.4162f,0.3014f},3.6400f,0.0000f,0.0000f,0.4278f,0.5035f,1.0000f},
    {"METAL GRABADO",Plate,{0.5141f,0.4598f,0.3554f},3.6400f,0.0000f,0.0000f,0.3194f,0.5990f,1.0000f},
    {"METAL CEPILLADO",Plate,{0.5752f,0.6139f,0.6524f},3.6400f,0.0000f,0.0000f,0.2528f,0.6576f,1.0000f},
    {"FIBRA DE CARBONO",Plate,{0.1958f,0.2236f,0.2481f},3.6400f,0.0000f,0.0000f,0.2160f,0.6900f,1.0000f},
    {"CAUCHO",Cloth,{0.2030f,0.2106f,0.2336f},1.4800f,0.3100f,0.2900f,0.7735f,0.0974f,0.9000f},
    {"TELA IMPERMEABLE",Cloth,{0.1777f,0.2864f,0.3554f},1.1200f,0.4800f,0.5100f,0.2846f,0.3076f,0.8400f},
    {"TELA RASGADA",Cloth,{0.5281f,0.4763f,0.3721f},0.6300f,0.7400f,0.7700f,0.8574f,0.0613f,0.7300f},
    {"SEDA LUNAR",Cloth,{0.2028f,0.2533f,0.4131f},0.2900f,0.9400f,0.9600f,0.2394f,0.3271f,0.4900f},
    {"SEDA ESPIRITUAL",Cloth,{0.1397f,0.3723f,0.3620f},0.2900f,0.9400f,0.9600f,0.2873f,0.3064f,0.4900f},
    {"TELA CELESTIAL",Cloth,{0.2003f,0.3020f,0.4754f},0.2900f,0.9400f,0.9600f,0.3396f,0.2840f,0.4900f},
    {"TELA DE SOMBRAS",Cloth,{0.2109f,0.1439f,0.3300f},0.2900f,0.9400f,0.9600f,0.6306f,0.1588f,0.4900f},
    {"TELA DE FUEGO",Cloth,{0.5266f,0.1597f,0.1299f},0.6300f,0.7400f,0.7700f,0.4963f,0.2166f,0.7300f},
    {"TELA DE HIELO",Cloth,{0.3457f,0.5280f,0.6410f},0.6300f,0.7400f,0.7700f,0.2014f,0.3434f,0.7300f},
    {"CUERO DE DRAGON",Cloth,{0.3468f,0.1086f,0.1331f},1.4800f,0.3100f,0.2900f,0.4140f,0.2520f,0.9000f},
    {"ESCAMAS DE DRAGON",Cloth,{0.4817f,0.1560f,0.1576f},1.4800f,0.3100f,0.2900f,0.3232f,0.2910f,0.9000f},
    {"ESCAMAS DE SERPIENTE CELESTIAL",Cloth,{0.1021f,0.3994f,0.4510f},1.4800f,0.3100f,0.2900f,0.2441f,0.3250f,0.9000f},
    {"PELAJE ESPIRITUAL",Cloth,{0.3008f,0.4763f,0.5240f},0.8400f,0.6400f,0.7500f,0.6684f,0.1426f,0.7800f},
    {"PLUMAS DE FENIX",Cloth,{0.6819f,0.2679f,0.1108f},0.8400f,0.6400f,0.7500f,0.4246f,0.2474f,0.7800f},
    {"TEJIDO DE ENERGIA CHI",Cloth,{0.0900f,0.3367f,0.2857f},0.2900f,0.9400f,0.9600f,0.2871f,0.3065f,0.4900f},
    {"CRISTAL FLEXIBLE",Cloth,{0.3219f,0.4034f,0.5623f},0.6300f,0.7400f,0.7700f,0.1480f,0.3664f,0.7300f},
    {"MATERIA ABISAL",Cloth,{0.1741f,0.1115f,0.3227f},0.6300f,0.7400f,0.7700f,0.2044f,0.3421f,0.7300f},
    {"HILOS DE ORO ESPIRITUAL",Cloth,{0.5454f,0.3789f,0.1418f},0.2900f,0.9400f,0.9600f,0.2211f,0.3349f,0.4900f},
    {"CUERO",Cloth,{0.3944f,0.2103f,0.1314f},1.2500f,0.2800f,0.3000f,0.5566f,0.1907f,0.8800f},
    {"DIAMANTE",Gem,{0.7793f,0.9043f,0.9341f},2.4000f,0.0000f,0.0000f,0.0525f,0.8338f,1.0000f},
    {"ACERO",Plate,{0.7266f,0.7772f,0.8037f},3.9500f,0.0000f,0.0000f,0.2495f,0.6604f,1.0000f}
};
inline constexpr int count=int(std::size(profiles));
// Stored model IDs index profiles. The texture array has a separate stable order.
inline constexpr int baseSurfaceCount=129, surfaceCount=baseSurfaceCount+10;
inline constexpr int surfaceIndex[]={-1,41,44,27,129,130,69,39,42,40,30,131,31,15,46,38,70,71,72,73,74,45,75,76,77,78,28,132,33,32,79,50,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,17,18,19,20,21,22,23,24,25,26,34,35,36,47,48,49,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,43,37,29};
inline constexpr int constructionIndex[]={16,134,133,15,137,138,1,11,18,23,21,25,22,136,135,20};
static_assert(std::size(surfaceIndex)==count && count<200);
inline constexpr const Profile& get(int id){return profiles[id>=0&&id<count?id:0];}
inline float flutter(const Profile& p){return p.flexibility*p.wind/(.55f+.45f*p.mass);}
inline const char* shapeName(Shape s){switch(s){case Cloth:return "TELA / FLEXIBLE";case Plate:return "PLACA / RIGIDO";case Gem:return "GEMA / RIGIDO";default:return "SOLIDO / RIGIDO";}}
// Bind-space collision envelope after body morphs. The skirt is not
// skinned to individual glute/thigh volume: its lower radius never contracts.
struct DrapeProfile {
    Vec waist{3.0f,2.0f,2.0f},hip{4.0f,2.9f,3.0f}; // width, front, rear
    float height=1.f,beltRear=0.f;
    static constexpr int sectors=32;
    std::array<float,sectors> waistArc{},hipArc{};
    bool directional=false;
    float radial(float angle,float y)const{
        float drop=std::max(0.f,19.65f-(y+.2f)/height+.2f);
        if(!directional){auto r=radius(y);float x=std::sin(angle),z=std::cos(angle),rz=z>=0?r.z:r.y;return 1.f/std::hypot(x/r.x,z/rz);}
        float index=(angle/6.2831853f+.5f)*sectors;index-=std::floor(index/sectors)*sectors;
        int i=int(index),j=(i+1)%sectors;float t=index-i;
        float w=waistArc[i]+(waistArc[j]-waistArc[i])*t,h=hipArc[i]+(hipArc[j]-hipArc[i])*t;
        return w+(h-w)*std::min(1.f,drop/2.4f)+.055f*std::min(13.f,drop);
    }
    Vec radius(float y)const{
        float drop=std::max(0.f,19.65f-(y+.2f)/height+.2f);
        float t=std::min(1.f,drop/3.4f),flare=std::min(drop,13.f);
        Vec r=blank::mix(waist,hip,t);
        return blank::add(r,{.12f*flare,.075f*flare,.075f*flare});
    }
    Vec skirt(Vec p)const{
        float y=(p.y+.2f)/height-.2f;
        if(y>=19.65f)return p;
        float minRadius=radial(std::atan2(p.x,p.z),p.y);
        float e=std::hypot(p.x,p.z)/std::max(.1f,minRadius);
        if(e<1.f&&e>1.e-5f){float w=std::clamp((19.65f-y)/.75f,0.f,1.f);w=w*w*(3.f-2.f*w);float expand=1.f+(1.f/e-1.f)*w;p.x*=expand;p.z*=expand;}
        return p;
    }
    float rearWall(Vec p,bool skirtPresent)const{
        float y=(p.y+.2f)/height-.2f;
        Vec r=radius(p.y);
        if(!skirtPresent){
            // For bare hips stop expanding below the gluteal region.
            float fade=std::clamp((y-11.5f)/4.f,0.f,1.f);
            r=blank::mix(waist,hip,fade);
        }
        float side=std::abs(p.x)/(r.x+.20f);
        float wall=side<1.f?(r.z+.18f)*std::sqrt(std::max(0.f,1.f-side*side)):0.f;
        if(directional){
            // Curved cross-section, not a full-width tunnel. Iterate the
            // angle of the rear point to find the local radial envelope.
            auto row=skirtPresent?p.y:std::max(p.y,(16.4f+.2f)*height-.2f);
            float a=std::atan2(p.x,std::max(.1f,wall));
            for(int i=0;i<3;++i){float rad=radial(a,row)+.18f;wall=std::sqrt(std::max(0.f,rad*rad-p.x*p.x));a=std::atan2(p.x,std::max(.01f,wall));}
        }
        // Include the measured belt/jewel envelope, with soft vertical edges.
        float beltWeight=std::clamp(1.f-std::max(0.f,std::abs(y-20.05f)-.65f)/1.2f,0.f,1.f);
        beltWeight=beltWeight*beltWeight*(3.f-2.f*beltWeight);
        float beltSide=std::abs(p.x)/std::max(.1f,waist.x+.25f);
        float bowl=beltRear*std::sqrt(std::max(0.f,1.f-beltSide*beltSide));
        wall=std::max(wall,bowl*beltWeight+wall*(1-beltWeight));
        return wall;
    }
};
// Invert the actual animated pelvis basis, including custom rig scale.
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct DrapeFrame{
    Vec origin,x,y,z,ix{},iy{},iz{};
    DrapeFrame(Vec p,Vec a,Vec b,Vec c):origin(p),x(a),y(b),z(c){
        auto yz=cross(y,z),zx=cross(z,x),xy=cross(x,y);float det=dot(x,yz);
        if(std::abs(det)>1.e-9f){ix=blank::mul(yz,1.f/det);iy=blank::mul(zx,1.f/det);iz=blank::mul(xy,1.f/det);}
    }
    Vec toLocal(Vec p)const{
        auto d=blank::sub(p,origin);
        return {dot(d,ix),dot(d,iy),dot(d,iz)};
    }
    Vec toWorld(Vec p)const{return blank::add(origin,blank::add(blank::mul(x,p.x),blank::add(blank::mul(y,p.y),blank::mul(z,p.z))));}
};
// Smoothly integrate the hanging length instead of translating each row by
// an unrelated sinusoid. All columns use the same continuous field.
inline Vec capePoint(Vec q,Vec wind,Vec lag,float clock,const Profile& p,bool closeDrape=false,float fall=0){
    float pin=closeDrape?28.35f:29.15f;
    float length=closeDrape?23.7f:24.5f;
    float t=std::clamp((pin-q.y)/length,0.f,1.f);
    if(t<=0||p.flexibility<=0)return q;
    float response=std::clamp(flutter(p),0.f,1.4f);
    float ax=std::clamp(wind.x*.11f+lag.x*23.f,-.55f,.55f)*response;
    float az=std::clamp((closeDrape?0.f:.12f)+wind.z*.13f+lag.z*29.f+std::max(0.f,lag.y)*19.f,-.42f,.65f)*response;
    float lift=std::clamp(fall,0.f,1.f)*std::min(2.15f,2.45f*std::sqrt(response));
    float x=0,y=0,z=0;constexpr int steps=8;
    for(int i=0;i<steps;++i){
        float s=t*(i+.5f)/steps;
        float wave=std::sin(clock*(2.3f-.9f*p.damping)-s*6.f+q.x*.19f);
        float a=(ax*s+.085f*response*wave*s*s);
        float b=(az*s+.13f*response*std::cos(clock*1.65f-s*5.f+q.x*.23f)*s*s);
        if(closeDrape)b*=.85f;
        b+=lift*std::sqrt(s);
        x+=std::sin(a);z+=std::sin(b)*std::cos(a);y+=1-std::cos(a)*std::cos(b);
    }
    float ds=length*t/steps;
    return {q.x+x*ds,q.y+y*ds+lag.y*16.f*response*t*t,q.z+z*ds};
}
}
