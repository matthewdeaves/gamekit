/* twins.c -- The C beside the assembler under names of its own, so that
 * cycles.c can say what the assembler saves.
 */
#include <string.h>
#undef __mc68000__
#define GkBits1_Cell   C_GkBits1_Cell
#define GkBits1_Copy   C_GkBits1_Copy
#define GkPic_Fill     C_GkPic_Fill
#define GkPic_Frame    C_GkPic_Frame
#define GkFont_Text    C_GkFont_Text
#include "../src/core/gk_bits1.c"
#include "../src/core/gk_pic.c"
#include "../src/core/gk_font.c"
