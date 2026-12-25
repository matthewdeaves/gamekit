/* twins.c -- The C beside the assembler under names of its own, so that
 * cycles.c can say what the assembler saves.
 */
#include <string.h>
#undef __mc68000__
#define GkBits1_Cell   C_GkBits1_Cell
#define GkBits1_Pack   C_GkBits1_Pack
#define GkBits1_Packed C_GkBits1_Packed
#define GkBits1_Copy   C_GkBits1_Copy
#define GkPic_Fill     C_GkPic_Fill
#define GkPic_Frame    C_GkPic_Frame
#define GkKeep1_Draw   C_GkKeep1_Draw
#define GkKeep1_Mend   C_GkKeep1_Mend
#define GkReady1_Make  C_GkReady1_Make
#define GkReady1_Draw  C_GkReady1_Draw
#define GkFont_Text    C_GkFont_Text
#include "../src/core/gk_bits1.c"
#include "../src/core/gk_moves1.c"
#include "../src/core/gk_pic.c"
#include "../src/core/gk_font.c"
