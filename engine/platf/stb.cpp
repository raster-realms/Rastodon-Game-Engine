// The one place where the stb libraries (pictures and fonts) get compiled.
// Everyone else only includes their headers.
#define STB_IMAGE_IMPLEMENTATION
#include "../3rdparty/stb/stb_image.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "../3rdparty/stb/stb_truetype.h"
