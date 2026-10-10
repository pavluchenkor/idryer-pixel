#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct Glyph {
  unsigned offset;
  unsigned width;
  unsigned height;
  unsigned advance;
  int x;
  int y;
};

int main(int argc, char **argv) {
  if (argc != 4) {
    std::fprintf(stderr, "Usage: %s FONT.ttf PIXELS SYMBOL\n", argv[0]);
    return 1;
  }

  const int pixels = std::atoi(argv[2]);
  if (pixels < 1 || pixels > 127) return 1;

  FT_Library library;
  FT_Face face;
  if (FT_Init_FreeType(&library) || FT_New_Face(library, argv[1], 0, &face) ||
      FT_Set_Pixel_Sizes(face, 0, pixels)) {
    std::fprintf(stderr, "Could not open font: %s\n", argv[1]);
    return 1;
  }

  std::vector<uint8_t> bitmap;
  std::vector<Glyph> glyphs;
  for (unsigned codepoint = 32; codepoint <= 126; ++codepoint) {
    if (FT_Load_Char(face, codepoint, FT_LOAD_RENDER)) {
      std::fprintf(stderr, "Could not render codepoint %u\n", codepoint);
      return 1;
    }
    const FT_GlyphSlot slot = face->glyph;
    const FT_Bitmap &source = slot->bitmap;
    if (source.pixel_mode != FT_PIXEL_MODE_GRAY &&
        source.pixel_mode != FT_PIXEL_MODE_MONO) {
      std::fprintf(stderr, "Unsupported pixel mode %u at %u\n",
                   source.pixel_mode, codepoint);
      return 1;
    }

    glyphs.push_back({static_cast<unsigned>(bitmap.size()), source.width,
                      source.rows,
                      static_cast<unsigned>((slot->advance.x + 32) / 64),
                      slot->bitmap_left, -slot->bitmap_top});

    uint8_t packed = 0;
    unsigned bits = 0;
    for (unsigned y = 0; y < source.rows; ++y) {
      for (unsigned x = 0; x < source.width; ++x) {
        const uint8_t *row = source.buffer + y * source.pitch;
        const bool on = source.pixel_mode == FT_PIXEL_MODE_MONO
                            ? (row[x / 8] & (0x80 >> (x % 8))) != 0
                            : row[x] >= 128;
        packed = static_cast<uint8_t>((packed << 1) | on);
        if (++bits == 8) {
          bitmap.push_back(packed);
          packed = 0;
          bits = 0;
        }
      }
    }
    if (bits) bitmap.push_back(static_cast<uint8_t>(packed << (8 - bits)));
  }

  const std::string name = argv[3];
  std::printf("#pragma once\n#include <gfxfont.h>\n\n");
  std::printf("const uint8_t %sBitmaps[] PROGMEM = {\n", name.c_str());
  if (bitmap.empty()) bitmap.push_back(0);
  for (size_t i = 0; i < bitmap.size(); ++i) {
    std::printf("0x%02X,%s", bitmap[i], (i + 1) % 12 == 0 ? "\n" : " ");
  }
  std::printf("\n};\nconst GFXglyph %sGlyphs[] PROGMEM = {\n", name.c_str());
  for (const Glyph &g : glyphs) {
    std::printf("  {%u, %u, %u, %u, %d, %d},\n", g.offset, g.width,
                g.height, g.advance, g.x, g.y);
  }
  const unsigned line_height =
      static_cast<unsigned>((face->size->metrics.height + 32) / 64);
  std::printf("};\nconst GFXfont %s PROGMEM = {\n", name.c_str());
  std::printf("  (uint8_t *)%sBitmaps, (GFXglyph *)%sGlyphs, 32, 126, %u\n};\n",
              name.c_str(), name.c_str(), line_height);
  FT_Done_Face(face);
  FT_Done_FreeType(library);
}
