#include <algorithm>
#include <cassert>
#include <cstring>
#include <iterator>
#include <vector>

// Substitute only the Windows types and the form members used by the codec.
using BYTE = unsigned char;
struct BITMAPINFOHEADER { int biWidth; };
struct RGBQUAD { BYTE channels[4]; };
#include "../bmp256.h"

#define __fastcall
#define __int64 long long
struct TMainForm {
    unsigned __int64 BitPatterns[8][256];
    TMainForm() {
        #include "../build/patterns.inc"
    }
};
TMainForm window;
TMainForm *MainForm = &window;
struct TChildForm {
    void DecodeToBitmap(BYTE *, Bitmap256 *);
    void EncodeFromBitmap(Bitmap256 *, BYTE *);
    BYTE GetBP(BYTE *, int);
};
#include "../build/tiles.inc"

static Bitmap256 bitmap(TTileFormat format, int depth, void *pixels, int width)
{
    Bitmap256 bmp{};
    bmp.bminfo.bmiHeader.biWidth = width;
    bmp.bmTileWidth = bmp.bmTileHeight = 8;
    bmp.bmptr = pixels;
    bmp.decinfo = bmp.encinfo = {format, depth * 8, 0, depth, 0, 0, 1, 1};
    return bmp;
}

static void test_layouts()
{
    TChildForm form;
    alignas(8) BYTE pixels[64]{};
    BYTE tile[64]{};
    // First pixel uses the high bit of plane 0, last uses plane 1.
    tile[0] = 0x80;
    tile[8] = 0x01;
    auto bmp = bitmap(tfNES, 2, pixels, 8);
    form.DecodeToBitmap(tile, &bmp);
    assert(pixels[0] == 1 && pixels[7] == 2 && pixels[8] == 0);
    bmp.encinfo.tlfmt = tfGameBoy;
    form.EncodeFromBitmap(&bmp, tile);
    assert(tile[0] == 0x80 && tile[1] == 0x01 && tile[8] == 0);

    tile[0] = 0x21;
    bmp = bitmap(tfGenesis, 4, pixels, 8);
    form.DecodeToBitmap(tile, &bmp);
    assert(pixels[0] == 2 && pixels[1] == 1);
    bmp.decinfo.tlfmt = tfGBA;
    form.DecodeToBitmap(tile, &bmp);
    assert(pixels[0] == 1 && pixels[1] == 2);

    std::fill(std::begin(tile), std::end(tile), 0);
    tile[49] = 0x80;
    bmp = bitmap(tfSNES8BPP, 8, pixels, 8);
    form.DecodeToBitmap(tile, &bmp);
    assert(pixels[0] == 128 && pixels[1] == 0);
}

static void round_trip(TTileFormat format, int depth)
{
    // Place a 2x2 tile region inside a larger bitmap. Skip a tile per data row.
    alignas(8) BYTE pixels[32 * 32];
    std::fill(std::begin(pixels), std::end(pixels), 0xfe);
    auto bmp = bitmap(format, depth, pixels, 32);
    bmp.encinfo = bmp.decinfo = {format, depth * 8, 1, depth, 1, 1, 2, 2};
    const int size = bmp.encinfo.tlsize;
    std::vector<BYTE> data(6 * size);
    std::vector<BYTE> output(data.size(), 0xcd);
    for (size_t i = 0; i < data.size(); ++i)
        data[i] = static_cast<BYTE>(i * 37 + (i >> 3) + 9);

    TChildForm form;
    form.DecodeToBitmap(data.data(), &bmp);
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 32; ++x) {
            BYTE pixel = pixels[y * 32 + x];
            if (x < 8 || y < 8 || x >= 24 || y >= 24)
                assert(pixel == 0xfe);
            else if (format == tfRAW8)
                assert(pixel == data[(y - 8) * 24 + x - 8]);
            else
                assert(pixel < (1 << depth));
        }
    }
    form.EncodeFromBitmap(&bmp, output.data());
    const int unit = format == tfRAW8 ? 8 : size;
    for (size_t i = 0; i < data.size(); ++i)
        assert(output[i] == ((i / unit) % 3 == 2 ? 0xcd : data[i]));
}

int main()
{
    test_layouts();
    round_trip(tf1BPP, 1);
    for (auto format : {tfNES, tfGameBoy, tfVirtualBoy, tfNGPC})
        round_trip(format, 2);
    round_trip(tfSNES3BPP, 3);
    for (auto format : {tfSNES, tfSMS, tfGenesis, tfGBA})
        round_trip(format, 4);
    round_trip(tfSNES8BPP, 8);
    round_trip(tfRAW8, 8);
}
